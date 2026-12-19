string(RANDOM LENGTH 16 token)
set(dir "${CMAKE_CURRENT_BINARY_DIR}/garage-${token}")
file(MAKE_DIRECTORY "${dir}")
foreach(action park retrieve pickup resume)
  execute_process(COMMAND "${game}" "--test-${action}" WORKING_DIRECTORY "${dir}"
                  COMMAND_ERROR_IS_FATAL ANY)
endforeach()
file(REMOVE_RECURSE "${dir}")
