#!/usr/bin/env bash

set -euo pipefail

project_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
build_dir="$project_root/tests/.build"
cxx="${CXX:-g++}"
python="${PYTHON:-python3}"

mkdir -p "$build_dir"

sources=(
    test_common.cpp
    test_combinatorics.cpp
    test_fenwick_tree.cpp
    test_seg_tree.cpp
    test_treap.cpp
)

common_flags=(
    -std=c++20
    -Wall
    -Wextra
    -Wpedantic
)

run_cpp_suite() {
    local mode="$1"
    shift
    local mode_dir="$build_dir/$mode"
    mkdir -p "$mode_dir"

    for source in "${sources[@]}"; do
        local executable="$mode_dir/${source%.cpp}"
        "$cxx" "${common_flags[@]}" "$@" \
            "$project_root/tests/$source" -o "$executable"
        "$executable"
    done
}

echo "== Local/debug contract =="
run_cpp_suite local -DLOCAL -O0 -g

echo "== Release contract =="
run_cpp_suite release -DNDEBUG -O2

echo "== ASan + UBSan =="
ASAN_OPTIONS=detect_leaks=0 \
UBSAN_OPTIONS=print_stacktrace=1:halt_on_error=1 \
run_cpp_suite sanitizers \
    -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer

echo "== Amalgamation tool =="
"$python" "$project_root/tests/test_amalgamate.py"

generated="$build_dir/cbmain.generated.cpp"
"$python" "$project_root/amalgamate.py" \
    --input-file "$project_root/main.cpp" \
    --output-file "$generated"
cmp "$generated" "$project_root/cbmain.cpp"

"$cxx" "${common_flags[@]}" -O2 "$project_root/main.cpp" \
    -o "$build_dir/main"
"$cxx" "${common_flags[@]}" -O2 "$generated" \
    -o "$build_dir/cbmain"

echo "All tests passed."
