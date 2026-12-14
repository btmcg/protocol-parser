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

None are published. One day file (2019-12-30, 268,744,780 messages, 8.25
GB) on an AMD Ryzen 9 9950X shared with other jobs (load average 8-15),
gcc 16.2.1, pinned to one core, 7 timed runs after a warm-up pass, varied
(max-min)/min by about 54% for ``basic_book`` (28.4-43.7 s), 20% for
``mp_book`` (14.0-16.8 s) and 23% for ``hashed_book`` (17.7-21.7 s). The
ranges of the three books do not overlap, but the spread is too wide to
publish a figure. The cause was not isolated (other jobs on the machine,
and the 10 GB order table's memory traffic, are candidates); try a quiet
machine.
