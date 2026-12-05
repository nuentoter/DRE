if(DEFINED ROOM)
  set(room_args --room "${ROOM}")
endif()
execute_process(
  COMMAND "${BENCH}" ${room_args} --mode "${MODE}" --size 320x240 --tick "${TICK}" --snapshot "${IMAGE}"
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E compare_files "${IMAGE}" "${BASELINE}"
  COMMAND_ERROR_IS_FATAL ANY)
