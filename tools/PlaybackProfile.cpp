#include "audio/PulseMonitor.h"
#include "audio/Synth.h"
#include "core/Window.h"
#include "core/FramePacer.h"
#include "ui/Workbench.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

using namespace pw;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;

// Stop submissions for longer than the device queue, then resume the same engine.
static void pauseWindow(GLFWwindow* handle, Audio& audio) {
    glfwIconifyWindow(handle);
    glfwPollEvents();
    if (!glfwGetWindowAttrib(handle, GLFW_ICONIFIED))
        throw std::runtime_error("Window did not minimize");
    audio.reset();
    const auto until = Clock::now() + std::chrono::milliseconds(350);
    while (Clock::now() < until && !glfwWindowShouldClose(handle)) glfwWaitEventsTimeout(.05);
    if (glfwWindowShouldClose(handle)) throw std::runtime_error("Profile cancelled");
    glfwRestoreWindow(handle);
    glfwPollEvents();
    if (glfwGetWindowAttrib(handle, GLFW_ICONIFIED))
        throw std::runtime_error("Window did not restore");
}

// Keep the normal simulation, worker and device active. Only the final mix is muted.
static void profile(GLFWwindow* handle, Renderer& renderer, int model, int detail, int fps,
                    bool startupOnly = false, Audio* shared = nullptr, bool minimize = false, bool studio = false) {
    FramePacer pacer;
    const bool desktop = fps > 0;
    int width, height;
    glfwGetFramebufferSize(handle, &width, &height);
    View view;
    Workbench controls;
    view.detail = detail;
    Simulation sim(studio?studioPreset(model):preset(model));
    PulseMonitor pulses;
    auto local = shared ? nullptr : std::make_unique<Audio>();
    auto& audio = shared ? *shared : *local;
    if (shared) audio.reset();
    if (!audio.device) throw std::runtime_error("No Windows playback device");
    audio.mix.volume = 0;
    std::clog << "Preset " << model << ", " << width << " x " << height
              << ", detail " << view.detail << ", muted stereo\n";
    sim.advance({}, Command::ignition);
    sim.advance({}, Command::starter);
    const auto start = Clock::now();
    auto previous = start;
    // Include startup in the log so early interruptions remain visible.
    for (std::string_view phase : {"startup", "idle", "blips", "full"}) {
        const int limit = studio ? fps : shared && (phase == "idle" || phase == "blips") ? 30 : fps;
        if (minimize && model == 0 && phase == "blips") {
            pauseWindow(handle, audio);
            previous = Clock::now();
        }
        const double duration = studio && fps == 30 ? (phase=="startup"?5.:65.) : phase == "startup" ? 4. : desktop ? (phase == "blips" ? 7. : 4.) : 10.;
        std::vector<double> frames,blocksMs,queueMs;
        blocksMs.reserve(4096);queueMs.reserve(4096);
        frames.reserve(4096);
        double peakRpm = 0;
        const auto blocks = audio.completedBlocks();
        const auto gaps = audio.interruptions();
        const auto before = processUsage();
        const auto begin = Clock::now();
        auto end = begin;
        Frame worst{};
        size_t worstIndex = 0;
        double worstPoll = 0, worstSwap = 0;
        auto ms = [](Clock::duration d) { return Seconds(d).count()*1000; };
        do {
            glfwPollEvents();
            if (glfwWindowShouldClose(handle)) throw std::runtime_error("Profile cancelled");
            int w, h;
            glfwGetFramebufferSize(handle, &w, &h);
            if (w != width || h != height || glfwGetWindowAttrib(handle, GLFW_ICONIFIED))
                throw std::runtime_error("Profile window resized or minimized");
            const auto now = Clock::now();
            const double elapsed = Seconds(now - begin).count();
            const double dt = Seconds(now - previous).count();
            const bool blip = phase == "blips" && std::fmod(elapsed, 3.) < .5;
            double pedal = phase == "full" ? 1. : blip ? .8 : 0.;
            if(studio && phase=="full"){
                const auto& car=sim.read();
                const double part=std::fmod(elapsed,15.);
                pedal=part<7?1.:0.;
                if(part<7 && (car.gear==0 || (car.rpm>car.build.limit*.84 && car.gear<6)))
                    sim.advance({},Command::upshift);
                if(part>=7 && car.gear)sim.advance({},Command::neutral);
                if(car.braking!=(part>=7))sim.advance({},Action{Command::brake,part>=7?1.:0.});
            }
            const auto batch = sim.advance(now - previous, Action{Command::throttle, pedal});
            previous = now;
            const auto& state = sim.read();
            pulses.consume(batch);
            audio.push(state, batch, dt);
            if (!audio.device) throw std::runtime_error("Playback failed");
            const auto simulated = Clock::now();
            peakRpm = std::max(peakRpm, state.rpm);
            view.camera.yaw = .68f + static_cast<float>(Seconds(now - start).count() * .5);
            view.rotorAngle = std::fmod(view.rotorAngle + float(dt * 100 * state.turbine), 6.2831853f);
            renderer.begin();
            controls.draw(state, pulses.received, renderer.fonts, view);
            if (!view.show3D || view.detail != detail || view.lab)
                throw std::runtime_error("Profile scene changed");
            const auto built = Clock::now();
            const auto draws = renderer.draw(width, height, view);
            if (!draws.instances || glGetError() != GL_NO_ERROR)
                throw std::runtime_error("Invalid 3D frame");
            const auto rendered = Clock::now();
            glfwSwapBuffers(handle);
            const auto swapped = Clock::now();
            if(limit==30 && pacer.audioUpdateDue(end)){
                const auto mid=Clock::now();
                const auto delta=mid-previous;
                previous=mid;
                const auto half=sim.advance(delta);
                pulses.consume(half);
                audio.push(sim.read(),half,Seconds(delta).count());
                view.rotorAngle=std::fmod(view.rotorAngle+float(Seconds(delta).count()*100*sim.read().turbine),6.2831853f);
            }
            if (desktop) pacer.wait(end, limit);
            const auto next = Clock::now();
            frames.push_back(ms(next-end));
            const auto meter=audio.meter();
            blocksMs.push_back(meter.blockMs);queueMs.push_back(meter.queueMs);
            if (frames.back() > worst.total) {
                worstIndex = frames.size();
                worstPoll = ms(now-end);
                worstSwap = ms(swapped-rendered);
                worst = {frames.back(),ms(simulated-now),ms(built-simulated),ms(rendered-built),ms(next-swapped)};
            }
            end = next;
        } while (Seconds(end - begin).count() < duration);

        const auto after = processUsage();
        const auto counts = audio.interruptions();
        const auto recycled = audio.completedBlocks() - blocks;
        const double seconds = Seconds(end - begin).count();
        std::sort(frames.begin(), frames.end());
        std::sort(blocksMs.begin(),blocksMs.end());std::sort(queueMs.begin(),queueMs.end());
        const auto n = frames.size();
        const double cpu = (after.cpuSeconds - before.cpuSeconds) * 100 / (seconds * after.processors);
        std::cout << model << ',' << phase << ',' << seconds << ',' << n << ',' << n / seconds
                  << ',' << frames[(95*n-1)/100] << ',' << frames.back() << ','
                  << (frames.end() - std::upper_bound(frames.begin(), frames.end(), 1000./30))
                  << ',' << cpu << ',' << after.residentMiB << ',' << after.privateMiB
                  << ',' << peakRpm << ',' << recycled << ',' << counts.total() - gaps.total()
                  << ',' << counts.underruns - gaps.underruns << ',' << counts.overflows - gaps.overflows
                  << ',' << detail << ',' << limit << ',' << glfwGetWindowAttrib(handle,GLFW_VISIBLE) << ',' << worstIndex
                  << ',' << worstPoll << ',' << worst.simulation << ',' << worst.ui
                  << ',' << worst.render << ',' << worstSwap << ',' << worst.present << ',' << frames[(99*n-1)/100]
                  << ',' << blocksMs[(99*n-1)/100] << ',' << queueMs[(95*n-1)/100] << std::endl;
        if (!recycled || sim.read().rpm < 480) throw std::runtime_error("Engine or playback stopped");
        if (startupOnly) break;
    }
}

// Compare a throttle step to an identical continuation of idle. This measures
// an offset in simulated PCM, independently of event polling and device delay.
static void response(int model, int fps) {
    using namespace std::chrono_literals;
    Simulation idle(studioPreset(model));
    idle.advance({}, Command::ignition);
    idle.advance({}, Command::starter);
    auto sound = std::make_unique<Synth>();
    std::array<short, 2*48*34> a{}, b{};
    auto render = [fps](Simulation& sim, Synth& synth, auto& out, int frame) {
        const auto start = sim.read().tick;
        const auto batch = sim.advance(1'000'000'000ns*(frame+1)/fps - 1'000'000'000ns*frame/fps);
        const int count = static_cast<int>(sim.read().tick-start)*48;
        if (count <= 0 || 2*count > static_cast<int>(out.size()))
            throw std::runtime_error("Invalid response batch");
        synth.render(out.data(),count,sim.read(),batch,start*.001,Mix{});
        return count;
    };
    for (int i=0; i<fps*3; ++i) render(idle,*sound,a,i);
    if (idle.read().rpm<480) throw std::runtime_error("Idle failed");
    std::vector<double> offsets;
    for (int i=0; i<60; ++i) {
        auto rev=idle;
        auto branch=std::make_unique<Synth>(*sound);
        rev.advance({},Action{Command::throttle,1.});
        auto ref=idle;
        auto original=std::make_unique<Synth>(*sound);
        int samples=0;
        bool changed=false;
        for(int frame=i; frame<i+fps/5 && !changed; ++frame){
            const int n=render(ref,*original,a,frame);
            if(render(rev,*branch,b,frame)!=n)throw std::runtime_error("Mismatched clocks");
            const auto first=std::mismatch(a.begin(),a.begin()+2*n,b.begin()).first;
            changed=first!=a.begin()+2*n;
            samples+=static_cast<int>(first-a.begin())/2;
        }
        if(!changed)throw std::runtime_error("Throttle did not affect output");
        offsets.push_back(samples/48.);
        render(idle,*sound,a,i);
    }
    std::sort(offsets.begin(),offsets.end());
    std::cout<<model<<','<<fps<<','<<offsets.size()<<','<<offsets[29]<<','<<offsets[56]<<','<<offsets.back()<<'\n';
}

int main(int argc, char** argv) try {
    const std::string_view id = argc == 2 ? argv[1] : "";
    const bool desktop = id == "--desktop" || id == "--startup" || id == "--transitions" || id == "--soak";
    if (id=="--response") {
        std::cout<<"model,fps,trials,pcm_median_ms,pcm_p95_ms,pcm_max_ms\n";
        for(int model:{1,0,2})for(int fps:{30,60})response(model,fps);
        return 0;
    }
    const bool studio=id=="--studio" || id=="--studio60";
    if (argc != 1 && !desktop && !studio && (id.size() != 1 || id[0] < '0' || id[0] > '3')) {
        std::cerr << "Usage: playback_profile [0-3|--desktop|--startup|--transitions|--soak|--studio|--studio60|--response]\n";
        return 2;
    }
    std::cout << "model,phase,seconds,frames,fps,p95_ms,worst_ms,over_33ms,cpu_percent,"
                 "resident_MiB,private_MiB,peak_rpm,recycled_blocks,interruptions,"
                 "underruns,overflows,detail,cap,visible,worst_frame,poll_ms,sim_ms,ui_ms,"
                 "draw_ms,swap_ms,wait_ms,p99_ms,block_equiv_p99_ms,queue_p95_ms\n";
    Window window({}, false);
    auto* handle = window.handle();
    if(studio){
        glfwSetWindowAttrib(handle, GLFW_DECORATED, GLFW_FALSE);
        glfwSetWindowSize(handle,1280,1024);
        glfwPollEvents();
    }
    if (desktop) {
        glfwSetWindowAttrib(handle, GLFW_FOCUS_ON_SHOW, GLFW_FALSE);
        glfwSetWindowAttrib(handle, GLFW_RESIZABLE, GLFW_FALSE);
        glfwSetWindowTitle(handle, "PistonWorks  /  Muted performance test");
        glfwShowWindow(handle);
        glfwPollEvents();
    }
    glfwSwapInterval(1);
    Renderer renderer(handle);
    if(studio){
        for(int model:{1,0,2})profile(handle,renderer,model,1,id=="--studio60"?60:30,false,nullptr,false,true);
    }else if (id == "--transitions" || id == "--soak") {
        Audio shared;
        const int passes = id == "--soak" ? 3 : 1;
        for (int pass = 0; pass < passes; ++pass) {
            std::clog << "Sequence " << pass+1 << " of " << passes << '\n';
            for (int model : {0, 1, 2, 3, 0})
                profile(handle, renderer, model, 1, window.refreshRate(), false, &shared, passes == 1);
        }
    } else if (id == "--startup") {
        profile(handle, renderer, 0, 1, window.refreshRate(), true);
    } else if (desktop) {
        for (auto [model, detail] : {std::pair{0,1}, std::pair{3,1}, std::pair{3,2}})
            for (int fps : {window.refreshRate(), 30})
                profile(handle, renderer, model, detail, fps);
    } else if (argc == 2) profile(handle, renderer, id[0] - '0', 1, 0);
    else for (int model = 0; model < 4; ++model) profile(handle, renderer, model, 1, 0);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
