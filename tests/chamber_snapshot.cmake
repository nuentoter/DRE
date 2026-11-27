execute_process(
  COMMAND "${BENCH}" --mode "${MODE}" --size 320x240 --tick "${TICK}" --snapshot "${IMAGE}"
  COMMAND_ERROR_IS_FATAL ANY)
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E compare_files "${IMAGE}" "${BASELINE}"
  COMMAND_ERROR_IS_FATAL ANY)
