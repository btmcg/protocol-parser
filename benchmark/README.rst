##########
Benchmarks
##########

``parse/`` times the parser: message framing, decoding and order-book
updates, over one raw Nasdaq TotalView-ITCH 5.0 file that is already in
memory. ``benchmark_allocator.cpp`` holds the Google Benchmark
micro-benchmarks of the pool allocator.


parse
=====

``bench-parse`` loads the file into anonymous memory, walks the message
framing once (untimed) to count messages and find the largest order
reference number, then runs ``itch::parser::parse`` over the whole
buffer: one untimed warm-up pass, then ``RUNS`` timed passes, each with a
freshly constructed parser. Parser construction and destruction are
outside the timed region. There is no file I/O, decompression or output
inside it. Per-message latencies are not recorded: reading the clock per
message would cost about as much as parsing one.

The order book is chosen at compile time, so ``run.sh`` rebuilds
(``make clean`` first) with ``-DITCH_BOOK_TYPE=<book>`` for each book and
runs the binaries in turn, pinned with ``taskset``. The order table is
indexed by order reference number; ``-DITCH_MAX_NUM_ORDERS`` sizes it to
the file (default ``800'000'000`` entries, about 25 GB, in the parser
itself) and the benchmark refuses to run if the file's largest reference
does not fit.

.. code-block::

   gunzip -k 12302019.NASDAQ_ITCH50.gz
   CORE=3 RUNS=7 benchmark/parse/run.sh 12302019.NASDAQ_ITCH50
   make clean

The files are at https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/.

Memory needed: the file plus 32 bytes per order-table entry, plus the
books. Use a core that is otherwise idle, and note the machine's
governor and load when comparing numbers.


Results
=======

The table is in the top-level `README <../README.rst>`_. Provenance:

- File: ``12302019.NASDAQ_ITCH50`` (Nasdaq, 2019-12-30), gunzipped from the
  file at the link above: 268,744,780 messages, 8,251,407,909 bytes.
- Machine: AMD Ryzen 9 9950X (one core, ``taskset -c 3``), 60 GB RAM,
  Linux 7.3.8, gcc 16.2.1; flags ``-O3 -DNDEBUG -flto=auto
  -ffat-lto-objects -march=native -std=c++20`` (from ``nrmake``).
- Order table: ``-DITCH_MAX_NUM_ORDERS=310000000`` (about 10 GB).
- Spread, (max - min) / median over 7 runs: ``basic_book`` 4.6%,
  ``mp_book`` 5.1%, ``hashed_book`` 5.2%.
- The first ``hashed_book`` pass had a 19% spread (16.5-19.8 s, one slow
  run) while ``mp_book`` ran; it was repeated once on its own and that
  second pass is the one reported. The first pass's median was 17.2 s.
- Load: the host was shared with other jobs. The 5-minute load average was
  under 2 for 15 minutes before the first run; the 1-minute load average
  peaked at 2.9 during the runs.
- The same benchmark in the daytime, with other jobs running (load average
  8-15), varied 20-54%: 28.4-43.7 s (``basic_book``), 14.0-16.8 s
  (``mp_book``), 17.7-21.7 s (``hashed_book``). Do not compare numbers
  taken on a busy machine.
