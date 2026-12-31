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

enum {
    OP_LITERAL = 1,
    OP_EXCHANGE
};

typedef struct {
    unsigned char opcode;
    size_t operand;
} Instruction;

static void usage(FILE *stream) {
    fputs("usage: illi PROGRAM [--input TEXT] [--extended]\n"
          "       illi --version\n", stream);
}

static int is_instruction(unsigned char byte) {
    return byte == 'i' || byte == 'I' || byte == 'l' || byte == '1' ||
           byte == '!' || byte == '|' || byte == '[' || byte == ']';
}

static void print_forbidden(size_t position, unsigned char byte) {
    fprintf(stderr, "illi: %zu: forbidden character ", position + 1);
    switch (byte) {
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

/* Keep byte offsets in the original file even across split instructions. */
static size_t skip_newlines(const unsigned char *source, size_t length,
                            size_t position) {
    while (position < length && (source[position] == '\n' || source[position] == '\r')) {
        ++position;
    }
    return position;
}

static int compile_literal(const unsigned char *source, size_t length,
                           size_t *position, size_t second_bang,
                           Instruction *instruction) {
    static const char digits[] = "iIl1";
    size_t start = *position;
    size_t first_digit = skip_newlines(source, length, second_bang + 1);
    size_t cursor = first_digit;
    unsigned char value = 0;

    while (cursor < length) {
        const char *digit;

        size_t next = skip_newlines(source, length, cursor + 1);
        if (source[cursor] == '!' && next < length && source[next] == '!') {
            if (cursor == first_digit) {
                fprintf(stderr, "illi: %zu: empty base-4 literal\n", start + 1);
                return 0;
            }
            instruction->opcode = OP_LITERAL;
            instruction->operand = value;
            *position = next;
            return 1;
        }
        digit = memchr(digits, source[cursor], sizeof(digits) - 1);
        if (digit == NULL) {
            if (!is_instruction(source[cursor])) {
                print_forbidden(cursor, source[cursor]);
            } else {
                fprintf(stderr, "illi: %zu: invalid base-4 digit\n", cursor + 1);
            }
            return 0;
        }
        value = (unsigned char)((value * 4 + (digit - digits)) % 256);
        cursor = next;
    }

    fprintf(stderr, "illi: %zu: unterminated base-4 literal\n", start + 1);
    return 0;
}

static int compile_source(const unsigned char *source, size_t length,
                          int extended, Instruction **code_out,
                          size_t *count_out) {
    size_t allocation_length = length == 0 ? 1 : length;
    Instruction *code;
    size_t *stack;
    size_t stack_size = 0;
    size_t count = 0;
    size_t position;

    if (allocation_length > SIZE_MAX / sizeof(*code)) {
        fputs("illi: source is too large\n", stderr);
        return 0;
    }
    code = malloc(allocation_length * sizeof(*code));
    stack = malloc(allocation_length * sizeof(*stack));
    if (code == NULL || stack == NULL) {
        fputs("illi: out of memory\n", stderr);
        goto fail;
    }

    for (position = skip_newlines(source, length, 0); position < length;
         position = skip_newlines(source, length, position + 1), ++count) {
        unsigned char opcode = source[position];
        if (!is_instruction(opcode)) {
            print_forbidden(position, opcode);
            goto fail;
        }
        if (extended && (opcode == '!' || opcode == '[')) {
            size_t next = skip_newlines(source, length, position + 1);
            if (opcode == '!' && next < length && source[next] == '!') {
                if (!compile_literal(source, length, &position, next, &code[count])) {
                    goto fail;
                }
                continue;
            }
            if (opcode == '[' && next < length && source[next] == ']') {
                code[count].opcode = OP_EXCHANGE;
                position = next;
                continue;
            }
        }

        code[count].opcode = opcode;
        if (opcode == '[') {
            stack[stack_size++] = count;
            code[count].operand = position;
        } else if (opcode == ']') {
            size_t opening;
            if (stack_size == 0) {
                fprintf(stderr, "illi: %zu: unmatched ']'\n", position + 1);
                goto fail;
            }
            opening = stack[--stack_size];
            code[opening].operand = count;
            code[count].operand = opening;
        }
    }

    if (stack_size != 0) {
        fprintf(stderr, "illi: %zu: unmatched '['\n",
                code[stack[stack_size - 1]].operand + 1);
        goto fail;
    }

    free(stack);
    *code_out = code;
    *count_out = count;
    return 1;

fail:
    free(code);
    free(stack);
    return 0;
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

static int run(const unsigned char *source, size_t length, const char *input,
               int extended) {
    Instruction *code;
    size_t count;
    Tape tape;
    unsigned char spare = 0;
    size_t cursor = 0;
    size_t input_cursor = 0;
    size_t input_length = strlen(input);
    int ok = 1;

    if (!compile_source(source, length, extended, &code, &count)) {
        return 0;
    }
    if (!tape_init(&tape)) {
        free(code);
        return 0;
    }

    while (cursor < count) {
        const Instruction *instruction = &code[cursor];
        unsigned char value = tape.cells[tape.pointer];

        switch (instruction->opcode) {
        case OP_LITERAL:
            tape.cells[tape.pointer] = (unsigned char)instruction->operand;
            break;
        case OP_EXCHANGE:
            tape.cells[tape.pointer] = spare;
            spare = value;
            break;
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
                cursor = instruction->operand;
            }
            break;
        case ']':
            if (value != 0) {
                cursor = instruction->operand;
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
    free(code);
    return ok;
}

int main(int argc, char **argv) {
    const char *program = NULL;
    const char *input = "";
    unsigned char *source;
    size_t source_length;
    int extended = 0;
    int index;
    int result;

    for (index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--help") == 0 ||
            strcmp(argv[index], "-h") == 0) {
            usage(stdout);
            return 0;
        }
        if (strcmp(argv[index], "--version") == 0) {
            puts("illi 0.3.0");
            return 0;
        }
        if (strcmp(argv[index], "--extended") == 0) {
            extended = 1;
        } else if (strcmp(argv[index], "--input") == 0) {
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
    result = run(source, source_length, input, extended);
    free(source);
    return result ? 0 : 1;
}
