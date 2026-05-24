#include <stdio.h>
#include <stdint.h>
#include <inttypes.h>

#include <unistd.h>
#include <termios.h>
#include <fcntl.h>
#include <sys/types.h>

#include "command.h"

void program_device(int dev_fd);

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "Usage: programmer_host <serial_device>\n");
        return -1;
    }

    const char* dev_path = argv[1];
    int dev_fd = open(argv[1], O_RDWR | O_NONBLOCK);
    if (dev_fd < 0) {
        perror("open");
        return -1;
    }

    printf("start program device\n");
    program_device(dev_fd);

    {
        int ret = close(dev_fd);
        if (ret != 0) {
            perror("close");
            return -1;
        }
    }
    return 0;
}

int set_tty_mode(int dev_fd);

struct flash_data {
    uint16_t address;
    uint16_t* data;
    uint16_t size;
    struct flash_data* next;
};

struct flash_page {
    uint16_t address;
    uint16_t data[FLASH_PAGE_SIZE];
};

int32_t programming_flash(int dev_fd, struct flash_data* data);
int32_t sync_command(int dev_fd);
int32_t enter_programming_mode(int dev_fd);
int32_t exit_programming_mode(int dev_fd);
int32_t program_flash_page(int dev_fd, struct flash_page* page);
int32_t read_flash_word(int dev_fd, uint16_t addr);
int32_t read_signature_bytes(int dev_fd);

void program_device(int dev_fd) {
    if (!isatty(dev_fd)) {
        fprintf(stderr, "device is not a tty!!!\n");
        return;
    }

    {
        int ret = set_tty_mode(dev_fd);
        if (ret != 0) {
            return;
        }
    }

    printf("sync with device\n");
    while (1) {
        int ret = sync_command(dev_fd);
        if (ret == 0) {
            break;
        }
        printf("sync cmd return %d\n", ret);
        sleep(1);
    }
    printf("synced with device\n");

    printf("enter programming_mode\n");
    {
        int32_t ret = enter_programming_mode(dev_fd);
        if (ret != 0) {
            return;
        }
    }

    printf("read signature bytes\n");
    {
        int32_t ret = read_signature_bytes(dev_fd);
        if (ret < 0) {
            printf("read signature bytes fail\n");
            return;
        }
        printf("signature bytes: 0x%08"PRIx32"\n", ret);
        uint8_t bytes[3] = {ret, ret>>8, ret>>16};
        printf("signature bytes: 0x%02"PRIx8" 0x%02"PRIx8" 0x%02"PRIx8"\n", bytes[0], bytes[1], bytes[2]);
    }

    printf("read flash word\n");
    for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
        int32_t ret = read_flash_word(dev_fd, i);
        if (ret < 0) {
            printf("read flash word fail\n");
            return;
        }
        printf("0x%04"PRIx16" ", ret);
    }
    printf("\n");

    printf("program flash page\n");
    struct flash_page page = {
        .address = 0x0000,
        .data = {
            0x1122,0x2233,0x3344
        }
    };
    for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
        page.data[i] = ~i;
    }
    {
        int32_t ret = program_flash_page(dev_fd, &page);
        if (ret < 0) {
            printf("program flash page fail\n");
            return;
        }
    }

    printf("read flash word\n");
    for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
        int32_t ret = read_flash_word(dev_fd, i);
        if (ret < 0) {
            printf("read flash word fail\n");
            return;
        }
        printf("0x%04"PRIx16" ", ret);
    }
    printf("\n");

    printf("exit programming mode\n");
    exit_programming_mode(dev_fd);
}

void set_tty_mode_flags(struct termios* p_tty_mode);

int set_tty_mode(int dev_fd) {
    struct termios tty_mode;
    {
        int ret = tcgetattr(dev_fd, &tty_mode);
        if (ret != 0) {
            perror("tcgetattr");
            return -1;
        }
    }

    set_tty_mode_flags(&tty_mode);

    {
        int ret = tcsetattr(dev_fd, TCSAFLUSH, &tty_mode);
        if (ret != 0) {
            perror("tcsetattr");
            return -1;
        }
    }
    return 0;
}

void set_tty_mode_flags(struct termios* p_tty_mode) {
    p_tty_mode->c_lflag &= ~ICANON;
}

int32_t write_uint16_to_programmer(int dev_fd, uint16_t uint16) {
    int ret = write(dev_fd, &uint16, 2);
    if (ret != 2) {
        perror("write");
        return -1;
    }
    return 0;
}
int32_t read_uint16_from_programmer(int dev_fd) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(dev_fd, &fds);
    struct timeval wait_time = {.tv_sec=1, .tv_usec=0};

    if (select(dev_fd+1, &fds, NULL, NULL, &wait_time) == 1)
    {
        uint16_t data;
        int ret = read(dev_fd, &data, 2);
        if (ret != 2) {
            return -1;
        }
        else if (ret < 0){
            perror("read");
        }
        return data;
    }
    fprintf(stderr, "wait read ret time-out\n");
    return -1;
}
int32_t read_uint31_from_programmer(int dev_fd) {
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(dev_fd, &fds);
    struct timeval wait_time = {.tv_sec=1, .tv_usec=0};

    if (select(dev_fd+1, &fds, NULL, NULL, &wait_time) == 1)
    {
        int32_t data;
        int ret = read(dev_fd, &data, 4);
        if (ret != 4) {
            return -1;
        }
        else if (ret < 0){
            perror("read");
        }
        return data;
    }
    fprintf(stderr, "wait read ret time-out\n");
    return -1;
}
int32_t write_command(int dev_fd, uint16_t cmd) {
    return write_uint16_to_programmer(dev_fd, cmd);
}

int32_t get_command_ret(int dev_fd) {
    return read_uint16_from_programmer(dev_fd);
}

#define THROW_IF_NEGATIVE(v) if (v<0) { return -1; }

int32_t sync_command(int dev_fd) {
    THROW_IF_NEGATIVE(write_command(dev_fd, SYNC_COMMAND))
    return get_command_ret(dev_fd);
}

int32_t enter_programming_mode(int dev_fd) {
    THROW_IF_NEGATIVE(write_command(dev_fd, ENTER_PROGRAMMING_MODE))
    return get_command_ret(dev_fd);
}

int32_t exit_programming_mode(int dev_fd) {
    return write_command(dev_fd, EXIT_PROGRAMMING_MODE);
}

int32_t program_flash_page(int dev_fd, struct flash_page* page) {
    THROW_IF_NEGATIVE(write_command(dev_fd, PROGRAMMING_FLASH_PAGE))
    THROW_IF_NEGATIVE(write_uint16_to_programmer(dev_fd, page->address))
    for (int i = 0; i < FLASH_PAGE_SIZE; i++) {
        THROW_IF_NEGATIVE(write_uint16_to_programmer(dev_fd, page->data[i]))
    }
    return 0;
}

int32_t read_flash_word(int dev_fd, uint16_t addr) {
    THROW_IF_NEGATIVE(write_command(dev_fd, READING_FLASH_WORD))
    THROW_IF_NEGATIVE(write_uint16_to_programmer(dev_fd, addr))
    return read_uint16_from_programmer(dev_fd);
}

int32_t read_signature_bytes(int dev_fd) {
    THROW_IF_NEGATIVE(write_command(dev_fd, READING_SIGNATURE_BYTES))
    return read_uint31_from_programmer(dev_fd);
}

int programming_flash_data(int dev_fd, uint16_t addr, uint16_t* data, uint16_t size);

int programming_flash(int dev_fd, struct flash_data* data) {
    while (data) {
        int ret = programming_flash_data(dev_fd, data->address, data->data, data->size);
        if (ret != 0) {
            fprintf(stderr, "program flash fail\n");
            return -1;
        }
        data = data->next;
    }
    return 0;
}

int programming_flash_page(int dev_fd, uint16_t addr, uint16_t* page_data) {
    {
        uint16_t cmd = PROGRAMMING_FLASH_PAGE;
        int ret = write(dev_fd, &cmd, 2);
        if (ret != 0) {
            perror("write command");
            return -1;
        }
    }

    {
        int ret = write(dev_fd, &addr, 2);
        if (ret != 0) {
            perror("write address");
            return -1;
        }
    }

    {
        int ret = write(dev_fd, page_data, FLASH_PAGE_SIZE);
        if (ret != 0) {
            perror("write data");
            return -1;
        }
    }

    {
        uint16_t cmd_ret;
        int ret = read(dev_fd, &cmd_ret, 2);
        if (ret != 0) {
            perror("read command return");
            return -1;
        }

        if (cmd_ret != 0) {
            fprintf(stderr, "program flash fail");
            return -1;
        }
    }
    return 0;
}

int programming_flash_data(int dev_fd, uint16_t addr, uint16_t* data, uint16_t size) {
    if ( (addr & FLASH_PAGE_SIZE_MASK) != addr) {
        fprintf(stderr, "address is not page alignment");
        return -1;
    }

    if ( (size & FLASH_PAGE_SIZE_MASK) != size) {
        fprintf(stderr, "size is not page alignment");
        return -1;
    }

    int page_count = size >> FLASH_PAGE_SIZE_BIT_OFF;

    for (int i = 0; i < page_count; i++) {
        int ret = programming_flash_page(dev_fd, addr, data+(i<<FLASH_PAGE_SIZE_BIT_OFF));
        if (ret != 0) {
            fprintf(stderr, "program one flash page fail");
            return -1;
        }
    }

    return 0;
}
