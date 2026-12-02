#pragma once

#include <system_error>
#include <iterator>
#include <expected>
#include <memory>
#include <print>
#include <span>

#ifdef __ARM_NEON
#include <arm_neon.h>
#include <cstdint>

inline std::uint64_t newline_mask64(const std::uint8_t* p) {
    const uint8x16_t nl = vdupq_n_u8('\n');
    const uint8x16_t m0 = vceqq_u8(vld1q_u8(p +  0), nl);
    const uint8x16_t m1 = vceqq_u8(vld1q_u8(p + 16), nl);
    const uint8x16_t m2 = vceqq_u8(vld1q_u8(p + 32), nl);
    const uint8x16_t m3 = vceqq_u8(vld1q_u8(p + 48), nl);

    const uint8x16_t bits = {1, 2, 4, 8, 16, 32, 64, 128, 1, 2, 4, 8, 16, 32, 64, 128};
    uint8x16_t s = vpaddq_u8(vpaddq_u8(vandq_u8(m0, bits), vandq_u8(m1, bits)),
                             vpaddq_u8(vandq_u8(m2, bits), vandq_u8(m3, bits)));
    s = vpaddq_u8(s, s);
    return vgetq_lane_u64(vreinterpretq_u64_u8(s), 0);
}

#elif __AVX__
#include <avx>

#else



#endif

struct file_deleter {
    void operator()(std::FILE* f) { std::fclose(f); }
};

class ChunkedReader {
    using file_ptr = std::unique_ptr<std::FILE, file_deleter>;
    using line_type = std::span<unsigned char>;

    static const std::size_t BUFFER_SIZE = 1024 * 1024 * 10;

public:
    class iterator {
    public:
        using value_type = line_type;
        using difference_type = std::ptrdiff_t;

        explicit iterator(ChunkedReader* reader) : reader_(reader) {}

        iterator& operator++() {
            reader_->advance();
            return *this;
        }

        iterator operator++(int) {
            iterator tmp = *this;
            reader_->advance();
            return tmp;
        }

        value_type operator*() const {
            return reader_->current_line();
        }

        friend bool operator==(const iterator& it, std::default_sentinel_t) {
            return it.reader_->done();
        }

    private:
        ChunkedReader* reader_;
    };

    [[nodiscard]] static std::expected<ChunkedReader, std::error_code> create(std::string file) noexcept {
        file_ptr f = file_ptr(std::fopen(file.c_str(), "r"));
        if (!f) {
            return std::unexpected(std::error_code(errno, std::generic_category()));
        }
        std::setvbuf(f.get(), nullptr, _IONBF, 0); // disable std::FILE double buffering

        auto reader = ChunkedReader(std::move(f));
        reader.advance();

        return reader;
    };

    iterator begin() {
        return iterator(this);
    }

    std::default_sentinel_t end() {
        return std::default_sentinel;
    }

    void advance() noexcept {
        read_line();
    }

    iterator::value_type current_line() const noexcept {
        return current_line_;
    }

    bool done() const noexcept {
        return done_;
    }

private:
    explicit ChunkedReader(file_ptr&& f)
        : file_(std::move(f)), buffer_(std::make_unique<unsigned char[]>(BUFFER_SIZE + 64)),
        crnt_(buffer_.get()), data_end_(buffer_.get()) {}

    void read_line() {
        while (!done_) {
            //auto start = crnt_;
            //auto nl = static_cast<unsigned char*>(std::memchr(start, '\n', data_end_ - start));

            //if (mask > 0) [[likely]] {
            //    current_line_ = std::span<unsigned char>(start, nl - start);
            //    crnt_ = nl+1;
            //    return;
            //}

            for (auto block = crnt_; block < data_end_; block += 64) {
                auto mask = newline_mask64(block);
                auto valid = data_end_ - block;
                if (valid < 64) mask &= (std::uint64_t{1} << valid) - 1; // drop bytes past data_end_

                if (mask) [[likely]] {
                    auto nl = block + std::countr_zero(mask);
                    current_line_ = std::span<unsigned char>(crnt_, nl);
                    crnt_ = nl + 1;
                    return;
                }
            }

            // ptr invalid, eof reached, and crnt_ == data_end_ => everything read and nothing left
            if (eof_ && crnt_ == data_end_) {
                done_ = true;
                return;
            }

            // ptr invalid and eof reached => last line
            if (eof_) {
                current_line_ = std::span<unsigned char>(crnt_, data_end_);
                crnt_ = data_end_;
                return;
            }

            // ptr invalid and eof not reached => more to read
            if (!eof_) [[unlikely]] {
                auto rest = data_end_ - crnt_;
                if (static_cast<std::size_t>(rest) == BUFFER_SIZE) {
                    std::println(stderr, "line is longer than buffer");
                    done_ = true;
                    return;
                }

                std::memmove(buffer_.get(), crnt_, rest);
                auto n = std::fread(buffer_.get() + rest, 1, BUFFER_SIZE - rest, file_.get());

                if (std::ferror(file_.get())) {
                    std::println(stderr, "fread error");
                    done_ = true;
                    return;
                }

                if (n < BUFFER_SIZE - rest) { eof_ = true; }

                data_end_ = buffer_.get() + rest + n;
                crnt_ = buffer_.get();
            }
        }
    }

    file_ptr file_;
    std::unique_ptr<unsigned char[]> buffer_;

    unsigned char *crnt_, *data_end_;
    bool eof_ = false, done_ = false;

    line_type current_line_;
};
