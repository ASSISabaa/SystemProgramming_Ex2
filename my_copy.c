#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

#define CHUNK_SIZE 4096  // Using 4KB chunk size to match standard page size

/*
 * Helper: Write specific amount of bytes to a file descriptor.
 * Loops to ensure all data is written even if partial writes occur.
 */
int write_n_bytes(int fd, const char *buffer, ssize_t n) {
    ssize_t total_written = 0;
    while (total_written < n) {
        ssize_t w = write(fd, buffer + total_written, n - total_written);
        if (w == -1) {
            return -1; // Error occurred
        }
        total_written += w;
    }
    return 0; // Success
}

/*
 * Helper: Print message to Standard Output or Error.
 */
void print_msg(int fd, const char *str) {
    write_n_bytes(fd, str, strlen(str));
}

/*
 * Logic: Check if user wants to overwrite an existing file.
 * Returns 1 for YES, 0 for NO.
 */
int confirm_overwrite(const char *filename) {
    (void)filename; // Unused parameter
    char input_char;
    char newline_char;

    while (1) {
        print_msg(STDOUT_FILENO, "Target file exists. Overwrite? (y/n): ");
        
        ssize_t r = read(STDIN_FILENO, &input_char, 1);
        if (r <= 0) return 0; // Error or EOF

        // Consume the newline key press
        read(STDIN_FILENO, &newline_char, 1);

        if (input_char == 'y' || input_char == 'Y') return 1;
        if (input_char == 'n' || input_char == 'N') return 0;
    }
}

int main(int argc, char *argv[]) {
    // 1. Argument Validation
    if (argc != 3) {
        print_msg(STDERR_FILENO, "Usage: ./copy_my <src> <dest>\n");
        exit(EXIT_FAILURE);
    }

    const char *source_file = argv[1];
    const char *dest_file = argv[2];

    // 2. Open Source
    int fd_in = open(source_file, O_RDONLY);
    if (fd_in == -1) {
        print_msg(STDERR_FILENO, "Error: Cannot open source file.\n");
        exit(EXIT_FAILURE);
    }

    // 3. Open Destination (Check Existence)
    // O_EXCL makes open fail if file exists
    int fd_out = open(dest_file, O_WRONLY | O_CREAT | O_EXCL, 0644);
    
    if (fd_out == -1) {
        if (errno == EEXIST) {
            // File exists, ask user
            if (!confirm_overwrite(dest_file)) {
                print_msg(STDOUT_FILENO, "Operation cancelled.\n");
                close(fd_in);
                exit(EXIT_SUCCESS);
            }
            // Re-open with Truncate
            fd_out = open(dest_file, O_WRONLY | O_CREAT | O_TRUNC, 0644);
            if (fd_out == -1) {
                print_msg(STDERR_FILENO, "Error: Cannot overwrite file.\n");
                close(fd_in);
                exit(EXIT_FAILURE);
            }
        } else {
            print_msg(STDERR_FILENO, "Error: Cannot create destination file.\n");
            close(fd_in);
            exit(EXIT_FAILURE);
        }
    }

    // 4. Copy Process
    char buf[CHUNK_SIZE];
    ssize_t n_read;
    
    while ((n_read = read(fd_in, buf, CHUNK_SIZE)) > 0) {
        if (write_n_bytes(fd_out, buf, n_read) == -1) {
            print_msg(STDERR_FILENO, "Error: Write operation failed.\n");
            close(fd_in);
            close(fd_out);
            exit(EXIT_FAILURE);
        }
    }

    if (n_read == -1) {
        print_msg(STDERR_FILENO, "Error: Read operation failed.\n");
    } else {
        print_msg(STDOUT_FILENO, "File copied successfully.\n");
    }

    // 5. Cleanup
    close(fd_in);
    close(fd_out);
    
    return 0;
}