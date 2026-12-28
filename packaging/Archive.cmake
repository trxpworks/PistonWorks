set(stage "${CMAKE_CURRENT_BINARY_DIR}/portable")
file(MAKE_DIRECTORY "${stage}")
file(COPY "${APP}" "${GUIDE}" "${NOTICES}" DESTINATION "${stage}")
execute_process(COMMAND "${CMAKE_COMMAND}" -E tar cf ../PistonWorks-portable.zip --format=zip --
  PistonWorks.exe "Getting started.txt" "Third-party notices.txt"
  WORKING_DIRECTORY "${stage}" COMMAND_ERROR_IS_FATAL ANY)
