// Times itch::parser (parsing plus order-book updates) over a raw ITCH 5.0 file
// that is already in memory. No file I/O, decompression or output happens in
// the timed region. See benchmark/README.rst.

#include "itch/instrument.hpp"
#include "itch/parser.hpp"
#include "util/time.hpp"
#include <endian.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <memory>
#include <vector>

#define BENCH_STR_(x) #x
#define BENCH_STR(x) BENCH_STR_(x)


namespace { // unnamed

    using clock_type = std::chrono::steady_clock;

    struct data_file
    {
        std::uint8_t* ptr = nullptr;
        std::size_t size = 0;
    };

    // reads the whole file into anonymous, pre-faulted memory
    data_file
    load(char const* path)
    {
        int const fd = ::open(path, O_RDONLY);
        if (fd == -1) {
            std::perror("open");
            std::exit(EXIT_FAILURE);
        }
        std::size_t const size = static_cast<std::size_t>(::lseek(fd, 0, SEEK_END));
        ::lseek(fd, 0, SEEK_SET);

        void* mem = ::mmap(nullptr, size, PROT_READ | PROT_WRITE,
                MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
        if (mem == MAP_FAILED) { // NOLINT
            std::perror("mmap");
            std::exit(EXIT_FAILURE);
        }

        auto* p = static_cast<std::uint8_t*>(mem);
        std::size_t done = 0;
        while (done < size) {
            ssize_t const n = ::read(fd, p + done, std::min<std::size_t>(size - done, 1 << 26));
            if (n <= 0) {
                std::perror("read");
                std::exit(EXIT_FAILURE);
            }
            done += static_cast<std::size_t>(n);
        }
        ::close(fd);
        return {p, size};
    }

    struct scan_result
    {
        std::uint64_t msgs = 0;
        std::uint64_t max_order_ref = 0;
        std::size_t bytes = 0;
    };

    // Walks the message framing (untimed): counts messages and finds the
    // largest order reference number, which must fit in the order table.
    scan_result
    scan(data_file const& f)
    {
        scan_result r;
        std::size_t off = 0;
        while (off + 3 <= f.size) {
            std::uint16_t len = 0;
            std::memcpy(&len, f.ptr + off, sizeof(len));
            std::size_t const msg_len = std::size_t{be16toh(len)} + sizeof(len);
            if (off + msg_len > f.size)
                break;

            char const type = static_cast<char>(f.ptr[off + 2]);
            // order reference number is at byte 11 after the 2-byte length
            // (type, locate, tracking, 6-byte timestamp); U carries two
            auto ref_at = [&](std::size_t o) {
                std::uint64_t ref = 0;
                std::memcpy(&ref, f.ptr + off + o, sizeof(ref));
                return be64toh(ref);
            };
            switch (type) {
                case 'A': case 'F': case 'E': case 'C': case 'X': case 'D':
                    r.max_order_ref = std::max(r.max_order_ref, ref_at(13));
                    break;
                case 'U':
                    r.max_order_ref = std::max({r.max_order_ref, ref_at(13), ref_at(21)});
                    break;
                default:
                    break;
            }
            ++r.msgs;
            off += msg_len;
        }
        r.bytes = off;
        return r;
    }

    // one full parse of the file with a fresh parser; returns elapsed seconds.
    // Construction and destruction of the parser are outside the timed region.
    double
    run_once(data_file const& f, std::size_t& bytes_processed)
    {
        auto p = std::make_unique<itch::parser<false>>(std::filesystem::path{}, false);
        auto const t0 = clock_type::now();
        bytes_processed = p->parse(f.ptr, f.size);
        auto const t1 = clock_type::now();
        return std::chrono::duration<double>(t1 - t0).count();
    }

} // namespace


int
main(int argc, char** argv)
{
    if (argc < 2 || argc > 3) {
        std::fprintf(stderr, "usage: %s <raw-itch-file> [runs=7]\n", argv[0]);
        return EXIT_FAILURE;
    }
    int const runs = argc == 3 ? std::atoi(argv[2]) : 7;
    if (runs < 1)
        return EXIT_FAILURE;

    tsc::init();

    std::fprintf(stderr, "loading %s into memory\n", argv[1]);
    data_file const f = load(argv[1]);

    scan_result const s = scan(f);
    if (s.max_order_ref >= static_cast<std::uint64_t>(ITCH_MAX_NUM_ORDERS)) {
        std::fprintf(stderr, "max order ref %llu does not fit the order table (%llu entries)\n",
                static_cast<unsigned long long>(s.max_order_ref),
                static_cast<unsigned long long>(ITCH_MAX_NUM_ORDERS));
        return EXIT_FAILURE;
    }

    std::size_t bytes = 0;
    std::fprintf(stderr, "warm-up pass\n");
    double const warm = run_once(f, bytes);
    std::fprintf(stderr, "  warm-up %.3f s\n", warm);
    if (bytes != s.bytes) {
        std::fprintf(stderr, "parser consumed %zu of %zu bytes\n", bytes, s.bytes);
        return EXIT_FAILURE;
    }

    std::vector<double> secs;
    for (int i = 0; i < runs; ++i) {
        secs.push_back(run_once(f, bytes));
        std::fprintf(stderr, "  run %d: %.3f s\n", i + 1, secs.back());
    }
    std::sort(secs.begin(), secs.end());

    double const mn = secs.front();
    double const mx = secs.back();
    double const med = runs % 2 ? secs[runs / 2] : (secs[runs / 2 - 1] + secs[runs / 2]) / 2;
    double const msgs = static_cast<double>(s.msgs);

    // one machine-readable line per invocation
    std::printf("book=%s runs=%d msgs=%llu bytes=%zu max_order_ref=%llu min_s=%.3f median_s=%.3f "
                "max_s=%.3f spread_pct=%.2f median_msgs_per_s=%.0f median_ns_per_msg=%.1f\n",
            BENCH_STR(ITCH_BOOK_TYPE), runs, static_cast<unsigned long long>(s.msgs), s.bytes,
            static_cast<unsigned long long>(s.max_order_ref), mn, med, mx, (mx - mn) / med * 100.0,
            msgs / med, med / msgs * 1e9);
    return EXIT_SUCCESS;
}
