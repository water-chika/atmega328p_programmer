#include <iostream>
#include <boost/asio/serial_port.hpp>
#include <boost/asio/read_until.hpp>
#include <boost/asio/write.hpp>
#include <boost/asio/posix/stream_descriptor.hpp>
#include <boost/asio/placeholders.hpp>
#include <boost/bind/bind.hpp>
#include <boost/smart_ptr/shared_ptr.hpp>
#include <boost/smart_ptr/make_shared.hpp>
#include <boost/container/vector.hpp>

#include "command.h"

class host {
public:
    using char_buffer = boost::array<char, 16>;
    using char_buffer_ptr = boost::shared_ptr<char_buffer>;
    host(boost::asio::io_context& io, const char* serial_device)
        : in_(io, ::dup(STDIN_FILENO)),
        out_(io, ::dup(STDOUT_FILENO)),
        port_(io, serial_device)
    {
        char_buffer_ptr serial_buf_ptr = boost::make_shared<char_buffer>();
        async_read_serial(serial_buf_ptr);
        char_buffer_ptr stdin_buf_ptr = boost::make_shared<char_buffer>();
        async_read_stdin(stdin_buf_ptr);
    }
    void async_read_serial(char_buffer_ptr buf_ptr) {
        port_.async_read_some(boost::asio::buffer(*buf_ptr),
                boost::bind(&host::process_serial_read, this,
                    buf_ptr,
                    boost::asio::placeholders::bytes_transferred,
                    boost::asio::placeholders::error
                    ));
    }
    void process_serial_read(char_buffer_ptr buf_ptr,
            std::size_t len,
            boost::system::error_code ec) {
        boost::asio::write(out_, boost::asio::dynamic_buffer(*buf_ptr), ec);
        async_read_serial(buf_ptr);
    }
    void async_read_stdin(char_buffer_ptr buf_ptr) {
        in_.async_read_some(boost::asio::buffer(*buf_ptr),
                boost::bind(&host::process_stdin_read, this,
                    buf_ptr,
                    boost::asio::placeholders::bytes_transferred,
                    boost::asio::placeholders::error
                    ));
    }
    void process_stdin_read(char_buffer_ptr buf_ptr,
            std::size_t len,
            boost::system::error_code ec) {
        if (line.size() + len > MAX_LINE_SIZE) {
            std::cerr << "input too long!!!" << std::endl;
            line.clear();
        }
        else {
            do {
            } while (1);
            std::move(buf_ptr->begin(), buf_ptr->begin()+len, std::back_inserter(line));
        }
        async_read_stdin(buf_ptr);
    }
private:
    boost::asio::posix::stream_descriptor in_;
    boost::asio::posix::stream_descriptor out_;
    boost::asio::serial_port port_;

    const static int MAX_LINE_SIZE = 32;
    std::vector<char> line;
};

int main() {
    try {
        boost::asio::io_context io_context;
        host host(io_context, "/dev/ttyUSB0");
        io_context.run();
    }
    catch (std::exception& e) {
        std::cerr << e.what() << std::endl;
    }
    return 0;
}
