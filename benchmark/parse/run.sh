#!/bin/sh
# Builds bench-parse once per order book type and times each on a raw
# (decompressed) ITCH 5.0 file held in memory, pinned to one core.
#
# usage: benchmark/parse/run.sh <raw-itch-file>
#   CORE=3                       cpu to pin to (taskset -c)
#   RUNS=7                       timed runs per book, after one warm-up pass
#   BOOKS="basic_book mp_book hashed_book"
#   MAX_ORDERS=310000000         order table entries; must exceed the file's
#                                largest order reference (bench-parse checks)
#
# Needs ~(file size + 32 bytes * MAX_ORDERS) of free memory. Run from the
# repository root. Leaves build products behind: run `make clean` afterwards.
set -eu

file=${1:?usage: $0 <raw-itch-file>}
core=${CORE:-3}
runs=${RUNS:-7}
books=${BOOKS:-basic_book mp_book hashed_book}
max_orders=${MAX_ORDERS:-310000000}

printf '# %s\n# %s\n# %s\n# %s\n' \
    "$(uname -srm)" \
    "$(grep -m1 'model name' /proc/cpuinfo | sed 's/.*: //')" \
    "$(g++ --version | head -n1)" \
    "file: $(basename "$file")"

for book in $books; do
    make clean >/dev/null
    CPPFLAGS="-DITCH_BOOK_TYPE=$book -DITCH_MAX_NUM_ORDERS=$max_orders" \
        make -j"$(nproc)" bench-parse >/dev/null
    cp bin/bench-parse "bin/bench-parse-$book"
done

for book in $books; do
    echo "# taskset -c $core bin/bench-parse-$book $file $runs" >&2
    taskset -c "$core" "bin/bench-parse-$book" "$file" "$runs"
done
