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

No benchmark results are published here. ``benchmark/parse`` times the
parser on a raw ITCH file held in memory (see `benchmark/README.rst
<benchmark/README.rst>`_), but on a shared machine the run-to-run spread
was 20-54%, far too wide to quote a number. Run it on a quiet machine
to get your own.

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
