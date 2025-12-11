#!/bin/bash
run-clang-tidy -p build-debug \
  -header-filter='^(src|examples|include)/' \
  | grep -vE 'Suppressed|warnings generated|Use -header-filter' \
  | tee temp/tidy.log \
  | grep -c "warning:"
