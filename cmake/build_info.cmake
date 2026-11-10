# SPDX-License-Identifier: Apache-2.0
# SPDX-FileCopyrightText: 2026 Tenstorrent USA, Inc.

# Generate build_info.c from its template. Run on every build with
#   cmake -DSRC_DIR=<tang> -DINPUT=<build_info.c.in> -DOUTPUT=<build_info.c> -P
# The build time changes on every run, so OUTPUT is rewritten and the banner
# recompiled on every build. Set SOURCE_DATE_EPOCH for a reproducible image.

execute_process(
  COMMAND git describe --always --dirty
  WORKING_DIRECTORY ${SRC_DIR}
  OUTPUT_VARIABLE VCS_TAG
  OUTPUT_STRIP_TRAILING_WHITESPACE
  ERROR_QUIET
  RESULT_VARIABLE git_result
)
if(NOT git_result EQUAL 0 OR VCS_TAG STREQUAL "")
  set(VCS_TAG "unknown")
endif()

string(TIMESTAMP BUILD_TIME "%Y-%m-%d %H:%M:%S UTC" UTC)

configure_file(${INPUT} ${OUTPUT} @ONLY)
