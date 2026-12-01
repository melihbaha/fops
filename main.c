#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifndef APP_NAME
#define APP_NAME "melih-tools"
#endif

#ifndef APP_VERSION
#define APP_VERSION "0.1.0"
#endif


typedef enum {
    TOKEN_UNKNOWN = 0,
    TOKEN_MAIN_FILE,
    TOKEN_MAIN_FILE_CREATE,
    TOKEN_HELP,
    TOKEN_VERSION,
    TOKEN_FILE,
    TOKEN_FILE_NAME,
    TOKEN_INPUT_MODE,
    TOKEN_TYPE_COUNT
} token_type_e;

typedef struct {
    token_type_e type;
    union {
        char *string_val;
    } data;
} token_s;

typedef struct {
    const char *name;
    token_type_e type;
} command_type_entry_s;

typedef enum : uint8_t {
    SEEN_NONE = 0,
    SEEN_UNKNOWN = 1u << 0,
    SEEN_MAIN_FILE = 1u << 1,
    SEEN_MAIN_FILE_CREATE = 1u << 2,
    SEEN_FILE = 1u << 3,
    SEEN_FILE_NAME = 1u << 4,
    SEEN_INPUT_MODE = 1u << 5
} token_seen_e;

static const command_type_entry_s COMMANDS[] = {
        {"create", TOKEN_MAIN_FILE_CREATE}, {"--help", TOKEN_HELP}, {"-h", TOKEN_HELP}, {"-v", TOKEN_VERSION},
        {"--version", TOKEN_VERSION},       {"--file", TOKEN_FILE}, {"-f", TOKEN_FILE}, {"--input", TOKEN_INPUT_MODE},
        {"-i", TOKEN_INPUT_MODE},
};
static constexpr size_t COMMANDS_COUNT = sizeof(COMMANDS) / sizeof(COMMANDS[0]);

#ifndef NDEBUG
static const char *const token_type_e_str[] = {[TOKEN_UNKNOWN] = "TOKEN_UNKNOWN",
                                               [TOKEN_MAIN_FILE] = "TOKEN_MAIN_FILE",
                                               [TOKEN_HELP] = "TOKEN_HELP",
                                               [TOKEN_VERSION] = "TOKEN_VERSION",
                                               [TOKEN_MAIN_FILE_CREATE] = "TOKEN_MAIN_FILE_CREATE",
                                               [TOKEN_FILE] = "TOKEN_FILE",
                                               [TOKEN_FILE_NAME] = "TOKEN_FILE_NAME",
                                               [TOKEN_INPUT_MODE] = "TOKEN_INPUT_MODE"};
static constexpr size_t TOKEN_TYPE_E_STR_COUNT = sizeof(token_type_e_str) / sizeof(token_type_e_str[0]);
static_assert(TOKEN_TYPE_COUNT == TOKEN_TYPE_E_STR_COUNT, "All enum values must have string names for debug");
#endif

static int token_main_file_index = -1;
static int token_file_name_index = -1;
[[maybe_unused]] static bool input_mode_enable = false;

/* input functions */
[[maybe_unused]] static char *input_get_string(char *target, int size);
static inline bool filename_cannot(const char *name);

/* token functions */
[[nodiscard("The token must be cleared")]] static bool clear_token(token_s *token, size_t size);

/* debug functions */
#ifndef NDEBUG
static void print_token(const token_s *token, size_t size);
#endif

/* print functions */
static void print_usage(FILE *stream, const char *prog_name);

/* file functions */
[[nodiscard]] static bool copy_stream(FILE *source, FILE *target);
[[nodiscard]] static bool is_same_file(FILE *source, const char *target_path);

static constexpr int param_limit = 255;

int main(const int argc, char *argv[]) {
    if (argc < 2) {
        /* check parameter number*/
        fputs("Not Enough Parameter\n", stderr);
        return EXIT_FAILURE;
    }

    /* create tokens according to argc */
    if (argc - 1 > param_limit) {
        fprintf(stderr, "You have entered too many parameters; parameter limit: %d\n", param_limit);
        return EXIT_FAILURE;
    }
    token_s token[param_limit];
    const int token_size = argc - 1;

    /* fill the tokens with zeros */
    const bool check_clear_token = clear_token(token, sizeof(token) / sizeof(token[0]));
    if (check_clear_token == false) {
        fputs("token could not be cleared\n", stderr);
        return EXIT_FAILURE;
    }

    /* token parsing section */
    for (int i = 1; i < argc; i++) {
        /* fill the tokens with their initial values */
        token[i - 1].data.string_val = argv[i];
        token[i - 1].type = TOKEN_UNKNOWN;

        /* define the type of token */
        for (size_t j = 0; j < COMMANDS_COUNT; j++) {
            if (strcmp(argv[i], COMMANDS[j].name) == 0) {
                /* interrupt for help */
                if (COMMANDS[j].type == TOKEN_HELP) {
                    print_usage(stdout, APP_NAME);
                    return EXIT_SUCCESS;
                }
                if (COMMANDS[j].type == TOKEN_VERSION) {
                    fprintf(stdout, "%s %s\n", APP_NAME, APP_VERSION);
                    return EXIT_SUCCESS;
                }
                /* if the token type is found, break for the next one */
                token[i - 1].type = COMMANDS[j].type;
                break;
            }
        }
    }

    /* section on interpreting unknown tokens */
    uint8_t token_flags = 0;

    for (int i = 0; i < token_size; i++) {
        switch (token[i].type) {
            case TOKEN_MAIN_FILE_CREATE: {
                if ((token_flags & SEEN_MAIN_FILE_CREATE) != 0) {
                    fputs("you can create only one file\n", stderr);
                    return EXIT_FAILURE;
                } else {
                    token_flags |= SEEN_MAIN_FILE_CREATE;
                }
                if (i + 1 < token_size) {
                    const token_s *create_file_token = &token[i + 1];
                    const char *create_file = token[i + 1].data.string_val;

                    if (create_file_token->type != TOKEN_UNKNOWN) {
                        fputs("file name cannot be a parameter\n", stderr);
                        return EXIT_FAILURE;
                    }
                    if (filename_cannot(create_file) == true) {
                        fputs("You have entered an invalid name in the Linux system\n", stderr);
                        return EXIT_FAILURE;
                    } else {
                        token_main_file_index = (int) (i + 1);
                        token[i + 1].type = TOKEN_MAIN_FILE;
                        token_flags |= SEEN_MAIN_FILE;
                        i++;
                        continue;
                    }
                } else {
                    fputs("A file name must follow the 'create' parameter\n", stderr);
                    return EXIT_FAILURE;
                }
            }

            case TOKEN_FILE: {
                if ((token_flags & SEEN_FILE) != 0) {
                    fputs("The --file parameter cannot be provided more than once\n", stderr);
                    return EXIT_FAILURE;
                } else {
                    token_flags |= SEEN_FILE;
                }

                if (i + 1 < token_size) {
                    if (token[i + 1].type != TOKEN_UNKNOWN) {
                        fputs("file name cannot be a parameter\n", stderr);
                        return EXIT_FAILURE;
                    }
                    char *s = token[i + 1].data.string_val;
                    if (s == nullptr) {
                        fputs("No File Detected\n", stderr);
                        return EXIT_FAILURE;
                    }

                    const char *const file_extension = strrchr(s, '.');
                    if (file_extension == nullptr) {
                        fputs("the file does not have an extension\n", stderr);
                        return EXIT_FAILURE;
                    }
                    if (strcmp(file_extension, ".txt") == 0) {
                        token[i + 1].type = TOKEN_FILE_NAME;
                        token_file_name_index = i + 1;
                        token_flags |= SEEN_FILE_NAME;
                        i++;
                    } else {
                        fputs("incompatible file extension\n", stderr);
                        return EXIT_FAILURE;
                    }
                } else {
                    fputs("an option argument must be provided for --file\n", stderr);
                    return EXIT_FAILURE;
                }
            } break;
            case TOKEN_INPUT_MODE:
                if ((token_flags & SEEN_INPUT_MODE) != 0) {
                    fputs("The input mode can be written to at most once\n", stderr);
                    return EXIT_FAILURE;
                } else {
                    token_flags |= SEEN_INPUT_MODE;
                }
                input_mode_enable = true;
                break;
            default:
                fputs("You have entered missing or incorrect parameters\n", stderr);
                return EXIT_FAILURE;
        }
    }

    /* the section for checking cross-relationships between tokens */
    static constexpr uint8_t MASK_FI = SEEN_FILE | SEEN_INPUT_MODE;
    if ((token_flags & SEEN_MAIN_FILE_CREATE) == 0 && (token_flags & MASK_FI) != 0) {
        fputs("To use the file-processing-based parameters, you must use the create parameter\n", stderr);
        return EXIT_FAILURE;
    }


#ifndef NDEBUG
    print_token(token, token_size);
#endif

    /* parameters implementation section */
    if ((token_flags & SEEN_MAIN_FILE_CREATE) != 0) {
        const char *target_path = token[token_main_file_index].data.string_val;
        FILE *source = nullptr;
        FILE *target = nullptr;
        int status = EXIT_FAILURE;

        if ((token_flags & SEEN_FILE) != 0) {
            const char *source_path = token[token_file_name_index].data.string_val;
            source = fopen(source_path, "rb");
            if (source == nullptr) {
                perror("Source file could not be opened");
                goto cleanup;
            }

            if (is_same_file(source, target_path)) {
                fputs("Source and target files cannot be the same file\n", stderr);
                goto cleanup;
            }
        }

        target = fopen(target_path, "wb");
        if (target == nullptr) {
            perror("Target file could not be created");
            goto cleanup;
        }

        if (source != nullptr) {
            if (!copy_stream(source, target)) {
                if (errno != 0) {
                    perror("File copy failed");
                } else {
                    fputs("File copy failed due to an unknown stream error\n", stderr);
                }
                goto cleanup;
            }
        }

        status = EXIT_SUCCESS;

    cleanup:
        if (source != nullptr && fclose(source) != 0) {
            perror("Source file could not be closed properly");
            status = EXIT_FAILURE;
        }
        if (target != nullptr && fclose(target) != 0) {
            perror("Target file could not be closed properly");
            status = EXIT_FAILURE;
        }
        if (status != EXIT_SUCCESS) {
            return EXIT_FAILURE;
        }
    }

    /* successfully log out */
    return EXIT_SUCCESS;
}

static char *input_get_string(char *target, const int size) {
    if (target == nullptr || size <= 1) {
        return nullptr;
    }

    if (fgets(target, size, stdin) == nullptr) {
        target[0] = '\0';
        return nullptr;
    }

    char *newline = strchr(target, '\n');
    if (newline != nullptr) {
        *newline = '\0';
        return target;
    }

    /* Short line ended with EOF before filling the buffer */
    if (feof(stdin) || strlen(target) < (size_t) (size - 1)) {
        return target;
    }

    /* Check the next char: if it is '\n' or EOF, the input fit exactly */
    int c = getchar();
    if (c == '\n' || c == EOF) {
        return target;
    }

    /* Input exceeded buffer size: discard the rest of the line and fail */
    while (c != '\n' && c != EOF) {
        c = getchar();
    }
    target[0] = '\0';
    return nullptr;
}

static inline bool filename_cannot(const char *name) {
    if (name == nullptr || name[0] == '\0') {
        return true;
    }
    if (strcmp(name, ".") == 0 || strcmp(name, "..") == 0) {
        return true;
    }
    if (strchr(name, '/') != nullptr || strlen(name) > NAME_MAX) {
        return true;
    }
    return false;
}

static void print_usage(FILE *stream, const char *prog_name) {
    if (stream == nullptr || prog_name == nullptr) {
        return;
    }
    fprintf(stream,
            "Usage: %s [OPTIONS]\n\n"
            "Options:\n"
            "  -v, --version    Show version info\n"
            "  -h, --help       Show this help message\n"
            "  create,          Open file (the next argument must be the filename)\n"
            "  -f, --file       Copy the contents of the file you want to open from this file\n"
            "  -i, --input      Add input from the terminal to the contents of the file you opened\n",
            prog_name);
}

#ifndef NDEBUG
static void print_token(const token_s *token, const size_t size) {
    if (token == nullptr || size == 0) {
        return;
    }

    constexpr int W_NUM = 14;
    constexpr int W_TYPE = 22;

    printf("%-*s | %-*s | %s\n", W_NUM, "TOKEN_NUMBER", W_TYPE, "TOKEN_TYPE", "TOKEN_VALUE");

    for (size_t i = 0; i < size; i++) {
        const size_t type_idx = (size_t) token[i].type;
        const char *type_str = "INVALID_TYPE";

        if (type_idx < (size_t) TOKEN_TYPE_COUNT && token_type_e_str[type_idx] != nullptr) {
            type_str = token_type_e_str[type_idx];
        }

        printf("%-*zu | %-*s | %s\n", W_NUM, i, W_TYPE, type_str,
               (token[i].data.string_val != nullptr) ? token[i].data.string_val : "NULL");
    }
}
#endif

static bool clear_token(token_s *token, const size_t size) {
    if (token == nullptr || size == 0) {
        return false;
    }
    memset(token, 0, sizeof(token_s) * size);
    for (size_t i = 0; i < size; i++) {
        token[i].type = TOKEN_UNKNOWN;
    }
    return true;
}

static bool is_same_file(FILE *source, const char *target_path) {
    if (source == nullptr || target_path == nullptr) {
        return false;
    }

    const int src_fd = fileno(source);
    if (src_fd < 0) {
        return false;
    }

    struct stat src_st = {0};
    struct stat tgt_st = {0};

    if (fstat(src_fd, &src_st) != 0) {
        return false;
    }
    if (stat(target_path, &tgt_st) != 0) {
        return false;
    }

    return src_st.st_dev == tgt_st.st_dev && src_st.st_ino == tgt_st.st_ino;
}

static bool copy_stream(FILE *source, FILE *target) {
    if (source == nullptr || target == nullptr) {
        return false;
    }

    constexpr size_t BUFFER_SIZE = 4096;
    unsigned char buffer[BUFFER_SIZE];
    size_t bytes_read;

    errno = 0;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), source)) > 0) {
        if (fwrite(buffer, 1, bytes_read, target) != bytes_read) {
            return false;
        }
    }

    return ferror(source) == 0;
}
