#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INITIAL_TAPE_SIZE 16

typedef struct {
    unsigned char *cells;
    size_t size;
    size_t pointer;
} Tape;

static void usage(FILE *stream) {
    fprintf(stream, "usage: illi PROGRAM [--input TEXT]\n");
}

static int is_instruction(unsigned char byte) {
    return byte == 'i' || byte == 'I' || byte == 'l' || byte == '1' ||
           byte == '!' || byte == '|' || byte == '[' || byte == ']';
}

static void print_forbidden(size_t position, unsigned char byte) {
    fprintf(stderr, "illi: %zu: forbidden character ", position + 1);
    switch (byte) {
    case '\n':
        fputs("'\\n'\n", stderr);
        break;
    case '\r':
        fputs("'\\r'\n", stderr);
        break;
    case '\t':
        fputs("'\\t'\n", stderr);
        break;
    case '\\':
        fputs("'\\\\'\n", stderr);
        break;
    case '\'':
        fputs("\"'\"\n", stderr);
        break;
    default:
        if (byte >= 32 && byte <= 126) {
            fprintf(stderr, "'%c'\n", byte);
        } else {
            fprintf(stderr, "'\\x%02x'\n", (unsigned int)byte);
        }
    }
}

static int read_file(const char *path, unsigned char **data, size_t *length) {
    FILE *file = fopen(path, "rb");
    long end;
    size_t size;
    unsigned char *buffer;

    if (file == NULL) {
        fprintf(stderr, "illi: %s: %s\n", path, strerror(errno));
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0 || (end = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0) {
        fprintf(stderr, "illi: %s: could not read file\n", path);
        fclose(file);
        return 0;
    }

    if ((uintmax_t)end > SIZE_MAX) {
        fprintf(stderr, "illi: %s: file is too large\n", path);
        fclose(file);
        return 0;
    }
    size = (size_t)end;
    buffer = malloc(size == 0 ? 1 : size);
    if (buffer == NULL) {
        fputs("illi: out of memory\n", stderr);
        fclose(file);
        return 0;
    }
    if (size != 0 && fread(buffer, 1, size, file) != size) {
        fprintf(stderr, "illi: %s: could not read file\n", path);
        free(buffer);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0) {
        fprintf(stderr, "illi: %s: could not close file\n", path);
        free(buffer);
        return 0;
    }

    *data = buffer;
    *length = size;
    return 1;
}

static int compile_source(const unsigned char *source, size_t length,
                          size_t **jumps_out) {
    size_t allocation_length = length == 0 ? 1 : length;
    size_t *jumps;
    size_t *stack;
    size_t stack_size = 0;
    size_t position;

    if (allocation_length > SIZE_MAX / sizeof(*jumps)) {
        fputs("illi: source is too large\n", stderr);
        return 0;
    }
    jumps = malloc(allocation_length * sizeof(*jumps));
    stack = malloc(allocation_length * sizeof(*stack));
    if (jumps == NULL || stack == NULL) {
        fputs("illi: out of memory\n", stderr);
        free(jumps);
        free(stack);
        return 0;
    }

    for (position = 0; position < length; ++position) {
        unsigned char instruction = source[position];
        if (!is_instruction(instruction)) {
            print_forbidden(position, instruction);
            free(jumps);
            free(stack);
            return 0;
        }
        if (instruction == '[') {
            stack[stack_size++] = position;
        } else if (instruction == ']') {
            size_t opening;
            if (stack_size == 0) {
                fprintf(stderr, "illi: %zu: unmatched ']'\n", position + 1);
                free(jumps);
                free(stack);
                return 0;
            }
            opening = stack[--stack_size];
            jumps[opening] = position;
            jumps[position] = opening;
        }
    }

    if (stack_size != 0) {
        fprintf(stderr, "illi: %zu: unmatched '['\n",
                stack[stack_size - 1] + 1);
        free(jumps);
        free(stack);
        return 0;
    }

    free(stack);
    *jumps_out = jumps;
    return 1;
}

static int tape_init(Tape *tape) {
    tape->cells = calloc(INITIAL_TAPE_SIZE, 1);
    if (tape->cells == NULL) {
        fputs("illi: out of memory\n", stderr);
        return 0;
    }
    tape->size = INITIAL_TAPE_SIZE;
    tape->pointer = INITIAL_TAPE_SIZE / 2;
    return 1;
}

static int tape_grow(Tape *tape, int grow_left) {
    size_t new_size;
    unsigned char *new_cells;

    if (tape->size > SIZE_MAX / 2) {
        fputs("illi: tape is too large\n", stderr);
        return 0;
    }
    new_size = tape->size * 2;
    new_cells = calloc(new_size, 1);
    if (new_cells == NULL) {
        fputs("illi: out of memory\n", stderr);
        return 0;
    }

    if (grow_left) {
        memcpy(new_cells + tape->size, tape->cells, tape->size);
        tape->pointer += tape->size;
    } else {
        memcpy(new_cells, tape->cells, tape->size);
    }
    free(tape->cells);
    tape->cells = new_cells;
    tape->size = new_size;
    return 1;
}

static int run(const unsigned char *source, size_t length, const char *input) {
    size_t *jumps;
    Tape tape;
    size_t cursor = 0;
    size_t input_cursor = 0;
    size_t input_length = strlen(input);
    int ok = 1;

    if (!compile_source(source, length, &jumps)) {
        return 0;
    }
    if (!tape_init(&tape)) {
        free(jumps);
        return 0;
    }

    while (cursor < length) {
        unsigned char instruction = source[cursor];
        unsigned char value = tape.cells[tape.pointer];

        switch (instruction) {
        case 'i':
            tape.cells[tape.pointer] = (unsigned char)(value + 1);
            break;
        case 'I':
            tape.cells[tape.pointer] = (unsigned char)(value - 1);
            break;
        case 'l':
            if (tape.pointer + 1 == tape.size && !tape_grow(&tape, 0)) {
                ok = 0;
                goto done;
            }
            ++tape.pointer;
            break;
        case '1':
            if (tape.pointer == 0 && !tape_grow(&tape, 1)) {
                ok = 0;
                goto done;
            }
            --tape.pointer;
            break;
        case '!':
            if (putchar(value) == EOF) {
                fputs("illi: could not write output\n", stderr);
                ok = 0;
                goto done;
            }
            break;
        case '|':
            tape.cells[tape.pointer] = input_cursor < input_length
                                           ? (unsigned char)input[input_cursor]
                                           : 0;
            ++input_cursor;
            break;
        case '[':
            if (value == 0) {
                cursor = jumps[cursor];
            }
            break;
        case ']':
            if (value != 0) {
                cursor = jumps[cursor];
            }
            break;
        }
        ++cursor;
    }
    if (fflush(stdout) == EOF) {
        fputs("illi: could not write output\n", stderr);
        ok = 0;
    }

done:
    free(tape.cells);
    free(jumps);
    return ok;
}

int main(int argc, char **argv) {
    const char *program = NULL;
    const char *input = "";
    unsigned char *source;
    size_t source_length;
    int index;
    int result;

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--help") == 0 ||
            strcmp(argv[index], "-h") == 0) {
            usage(stdout);
            return 0;
        }
        if (strcmp(argv[index], "--input") == 0) {
            if (++index == argc) {
                fputs("illi: --input requires a value\n", stderr);
                usage(stderr);
                return 2;
            }
            input = argv[index];
        } else if (program == NULL) {
            program = argv[index];
        } else {
            fprintf(stderr, "illi: unexpected argument: %s\n", argv[index]);
            usage(stderr);
            return 2;
        }
    }

    if (program == NULL) {
        usage(stderr);
        return 2;
    }
    if (!read_file(program, &source, &source_length)) {
        return 1;
    }
    result = run(source, source_length, input);
    free(source);
    return result ? 0 : 1;
}
