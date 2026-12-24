#!/bin/bash
# DLL を組み立てる。 b.sh [test]
cd "$(dirname "$0")/.."; cmd //c "src\\build.bat $1" 2>&1 | iconv -f cp932 -t utf-8 -c | grep -E 'error|warning'; ls -la build/${1:+$1/}winmm.dll
