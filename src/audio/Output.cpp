#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <xmmintrin.h>
#include "audio/Synth.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

namespace pw {
struct Audio::Output {
    HWAVEOUT handle{};
    HANDLE returned{};
    static constexpr int size=512;
    // Five blocks cover a full 30 Hz frame plus a delayed mid-frame update.
    static constexpr unsigned preroll=5;
    static_assert(preroll*size>Synth::rate/30);
    struct Block { WAVEHDR header{}; short data[size*2]{}; };
    // A 100 ms catch-up frame can submit ten blocks in addition to preroll.
    std::array<Block,15> blocks{};
    unsigned index=0;
    unsigned submitted=0;
    int filled=0;
    SampleClock clock;
    bool playing=false;
    Synth synth;
    std::array<short,9600> scratch{};

    // The simulation thread copies snapshots. Only the consumer synthesizes
    // and submits sound. The queue lock is never held during either operation.
    using Clock=std::chrono::steady_clock;
    struct Packet {Snapshot state; EventBatch events; Mix mix; double seconds; Clock::time_point sent;};
    Meter latest{};
    std::array<Packet,8> queue{};
    std::uint64_t lastTick{};
    size_t head{},pending{};
    std::mutex lock;
    std::condition_variable ready;
    bool flush{},quit{};
    std::atomic<bool> failed{};
    std::atomic<unsigned> underruns{},overflows{},completed{};
    std::thread worker;

    ~Output() {
        {
            std::lock_guard guard(lock);
            quit=true;
        }
        ready.notify_one();
        if(worker.joinable())worker.join();
        if(handle) {
            waveOutReset(handle);
            for(auto& b:blocks) if(b.header.dwFlags&WHDR_PREPARED)
                waveOutUnprepareHeader(handle,&b.header,sizeof(WAVEHDR));
            waveOutClose(handle);
        }
        if(returned)CloseHandle(returned);
    }
    bool submit(const Packet& p) {
        const double previous=clock.tick*.001;
        const int frames=clock.advance(p.state,p.seconds);
        if(!frames)return true;
        const auto begin=Clock::now();
        synth.render(scratch.data(),frames,p.state,p.events,previous,p.mix);
        const auto now=Clock::now();
        Meter measurement;
        measurement.blockMs=std::chrono::duration<double,std::milli>(now-begin).count()*size/frames;
        measurement.queueMs=std::chrono::duration<double,std::milli>(now-p.sent).count();
        const auto queuedBlocks=[this]{
            unsigned count=0;
            for(const auto& b:blocks)count+=(b.header.dwFlags&WHDR_INQUEUE)!=0;
            return count;
        };
        const auto before=queuedBlocks();
        measurement.queueMs+=before*1000.*size/Synth::rate;
        for(size_t i=0;i<measurement.samples.size();++i){
            const auto at=2*(i*frames/measurement.samples.size());
            measurement.samples[i]=(scratch[at]+scratch[at+1])/65536.f;
        }
        {
            std::lock_guard guard(lock);
            latest=measurement;
        }
        // Process every event through the synth, but after a drained device
        // discard the expired head of a long catch-up packet. Restart from
        // the latest preroll window instead of accumulating extra latency.
        int j=0;
        if(playing && !before && frames>=int(preroll)*size) {
            filled=0;
            j=frames-int(preroll)*size;
        }
        while(j<frames) {
            auto& block=blocks[index];
            while(block.header.dwFlags&WHDR_INQUEUE) {
                const auto result=WaitForSingleObject(returned,15);
                if(result==WAIT_FAILED)return false;
                std::lock_guard guard(lock);
                if(flush || quit)return true;
            }
            const int n=std::min(size-filled,frames-j);
            std::copy_n(scratch.data()+2*j,2*n,block.data+2*filled);
            filled+=n;
            j+=n;
            if(filled<size)break;
            filled=0;
            const auto queued=queuedBlocks();
            if(!queued) {
                if(playing) ++underruns;
                playing=false;
                if(waveOutPause(handle))return false;
            }
            if(submitted>=blocks.size() && (block.header.dwFlags&WHDR_DONE))++completed;
            if(waveOutWrite(handle,&block.header,sizeof(WAVEHDR)))return false;
            ++submitted;
            index=(index+1)%blocks.size();
            if(!playing && queued+1>=preroll) {
                if(waveOutRestart(handle))return false;
                playing=true;
            }
        }
        return true;
    }
    void run() {
        // Long decays after shutdown should never slow down the device thread.
        _MM_SET_FLUSH_ZERO_MODE(_MM_FLUSH_ZERO_ON);
        bool sync=true;
        Packet packet;
        for(;;) {
            std::unique_lock guard(lock);
            ready.wait(guard,[this]{return pending || flush || quit;});
            if(quit)return;
            if(flush) {
                flush=false;
                guard.unlock();
                if(waveOutReset(handle)){failed=true;return;}
                synth={};
                filled=0;
                index=0;
                submitted=0;
                playing=false;
                sync=true;
                continue;
            }
            packet=queue[head];
            --pending;
            head=(head+1)%queue.size();
            guard.unlock();
            if(sync) {
                const auto end=packet.state.tick;
                clock={end-std::min<std::uint64_t>(packet.events.motionCount,end),0.};
                sync=false;
            }
            if(!submit(packet)){failed=true;return;}
        }
    }
};
Audio::Audio():device(std::make_unique<Output>()) {
    WAVEFORMATEX format{WAVE_FORMAT_PCM,2,Synth::rate,Synth::rate*4,4,16,0};
    auto& o=*device;
    o.returned=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    if(!o.returned || waveOutOpen(&o.handle,WAVE_MAPPER,&format,
            reinterpret_cast<DWORD_PTR>(o.returned),0,CALLBACK_EVENT)!=MMSYSERR_NOERROR) {
        device.reset();
        return;
    }
    for(auto& b:o.blocks) {
        b.header.lpData=reinterpret_cast<char*>(b.data);
        b.header.dwBufferLength=sizeof(b.data);
        if(waveOutPrepareHeader(o.handle,&b.header,sizeof(WAVEHDR))) {device.reset();return;}
    }
    o.worker=std::thread(&Output::run,&o);
}
Audio::~Audio()=default;
Audio::Meter Audio::meter() const {
    if(!device)return {};
    std::lock_guard guard(device->lock);
    return device->latest;
}

Audio::Interruptions Audio::interruptions() const {
    if(!device)return {};
    return {device->underruns.load(),device->overflows.load()};
}

unsigned Audio::completedBlocks() const {
    return device?device->completed.load():0;
}
void Audio::reset() {
    if(!device)return;
    auto& o=*device;
    {
        std::lock_guard guard(o.lock);
        o.pending=0;
        o.lastTick=0;
        o.flush=true;
    }
    o.ready.notify_one();
}
void Audio::push(const Snapshot& s,const EventBatch& batch,double duration) {
    if(!device)return;
    auto& o=*device;
    if(o.failed){device.reset();return;}
    {
        std::lock_guard guard(o.lock);
        if(batch.reset || s.tick<o.lastTick || o.pending==o.queue.size()){
            if(o.pending==o.queue.size())++o.overflows;
            o.pending=0;
            o.flush=true;
        }
        o.lastTick=s.tick;
        auto& packet=o.queue[(o.head+o.pending)%o.queue.size()];
        packet.state=s;
        packet.events=batch;
        packet.mix=mix;
        packet.seconds=duration;
        packet.sent=Output::Clock::now();
        ++o.pending;
    }
    gaps=interruptions().total();
    o.ready.notify_one();
}
}
