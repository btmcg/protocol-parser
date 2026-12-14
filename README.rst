###############
protocol-parser
###############

Reads a raw Nasdaq `TotalView-ITCH 5.0 <ftp://emi.nasdaq.com/ITCH>`_
file, maintains a limit order book per instrument, and records per-
instrument statistics (open, close, high, low, trades, volume, order
counts, book depth). It is a testbed for comparing order-book designs
and pool allocators, written in C++20.

Order books
===========

Four book implementations live in ``src/itch``, each with its own unit
tests in ``test/itch``:

``basic_book``
    ``std::list`` price levels.
``mp_book``
    ``std::list`` price levels on a pool allocator (``src/allocator``).
``hashed_book``
    Pool-allocated list plus an ``std::unordered_map`` from price to
    level for look-up.
``map_book``
    ``std::map`` price levels on a pool allocator.

The parser uses one book type, chosen at compile time by the ``book``
member of ``itch::instrument`` in ``src/itch/instrument.hpp``
(``mp_book`` by default). ``basic_book``, ``mp_book`` and
``hashed_book`` build into the parser; ``map_book`` is unit-tested but
does not yet provide the depth statistics the parser reads.

Benchmarks
==========

Parsing plus book updates over one full day of ITCH 5.0 (Nasdaq,
2019-12-30: 268,744,780 messages, 8.25 GB), with the file already in
memory, one core, 7 timed runs per book after a warm-up pass:

===============  =======  ==========  =======  ==========  ==========
book             min (s)  median (s)  max (s)  messages/s  ns/message
===============  =======  ==========  =======  ==========  ==========
``basic_book``   20.44    20.95       21.40    12.8 M      77.9
``mp_book``      12.73    12.89       13.38    20.8 M      48.0
``hashed_book``  17.05    17.48       17.96    15.4 M      65.0
===============  =======  ==========  =======  ==========  ==========

Messages/s and ns/message are from the median. Machine: AMD Ryzen 9
9950X, Linux 7.3.8, gcc 16.2.1 (``-O3 -DNDEBUG -flto -march=native
-std=c++20``), pinned with ``taskset -c 3``; the order table was sized to
310,000,000 entries (the file's largest order reference is 308,631,072).
The host was shared but nearly idle: the 1-minute load average peaked at
2.9 during the runs. Command (details and caveats in `benchmark/README.rst
<benchmark/README.rst>`_):

.. code-block::

   CORE=3 RUNS=7 benchmark/parse/run.sh 12302019.NASDAQ_ITCH50

These are one machine, one day's file and one session; the (max - min) /
median spread was under about 5% for every book. On a busy host the same
runs varied by 20-54%. They compare the books with each other here, not
with anything else.

Credits
=======

The pool allocator in ``src/allocator`` is derived from
`foonathan/memory <https://github.com/foonathan/memory>`_, Copyright (C)
2015-2023 Jonathan Müller and foonathan/memory contributors, used under
the zlib licence (``src/allocator/LICENSE.foonathan-memory``). The files
there were adapted (reduced, made ``noexcept``/``constexpr``, moved out
of the ``foonathan::memory`` namespace) and are marked as altered
versions of that work. The rest of the repository is under the licence in
``LICENSE``.


Cloning repo and submodules
===========================

.. code-block::

   git clone --recursive https://github.com/btmcg/protocol-parser.git

or

.. code-block::

   git clone https://github.com/btmcg/protocol-parser.git
   git submodule update --init --recursive


Data source
===========

The raw ITCH data files can be found `here
<ftp://emi.nasdaq.com/ITCH>`_.


Building and running
====================

Needs a C++20 compiler (built and tested here with gcc 16.2.1), GNU
make and the submodules above. Third-party libraries (fmt, Catch2) come
in as submodules; the generated ITCH message header
``src/protocol/itch/itch.cppgen.hpp`` is committed, so no code
generation step is needed.

.. code-block::

   make -j parser test
   ./bin/test-runner
   ./bin/parser path/to/01302020.NASDAQ_ITCH50

``parser -h`` lists the options, including ``-s`` to write
per-instrument statistics to a CSV file.


build options
-------------

``make -j``
    Using gcc, build all targets with full optimizations, including
    benchmarks and tests. The benchmarks need Google Benchmark built
    as described in `README.dev <README.dev.rst>`_; to skip them, build
    ``parser`` and ``test`` as above.

``make COMPILER=clang -j``
    Same with clang. Not re-tested recently.

``make DEBUG=1 -j``
    Using gcc, build all targets with no optimizations and debug
    assertions included.

``make DEBUG=1 COMPILER=clang parser -j``
    Using clang, build only the parser (and dependencies) with no
    optimizations and debug assertions included.


Development
===========

See `README.dev <README.dev.rst>`_.
