#include <stdint.h>
#include <stddef.h>

#define VGA_WIDTH       80
#define VGA_HEIGHT      25
#define VGA_MEMORY      0xB8000

#define COMMAND_MAX     128
#define HISTORY_SIZE    8


/* =========================================================
   VGA COLORS
   ========================================================= */

typedef enum {
    COLOR_BLACK         = 0x0,
    COLOR_BLUE          = 0x1,
    COLOR_GREEN         = 0x2,
    COLOR_CYAN          = 0x3,
    COLOR_RED           = 0x4,
    COLOR_MAGENTA       = 0x5,
    COLOR_BROWN         = 0x6,
    COLOR_LIGHT_GREY    = 0x7,
    COLOR_DARK_GREY     = 0x8,
    COLOR_LIGHT_BLUE    = 0x9,
    COLOR_LIGHT_GREEN   = 0xA,
    COLOR_LIGHT_CYAN    = 0xB,
    COLOR_LIGHT_RED     = 0xC,
    COLOR_LIGHT_MAGENTA = 0xD,
    COLOR_LIGHT_BROWN   = 0xE,
    COLOR_WHITE         = 0xF
} vga_color_t;


#define MAKE_VGA_COLOR(fg, bg) \
    ((uint8_t)((fg) | ((bg) << 4)))

#define COLOR_DEFAULT \
    MAKE_VGA_COLOR(COLOR_LIGHT_GREY, COLOR_BLACK)

#define COLOR_PROMPT \
    MAKE_VGA_COLOR(COLOR_LIGHT_GREEN, COLOR_BLACK)

#define COLOR_ERROR \
    MAKE_VGA_COLOR(COLOR_LIGHT_RED, COLOR_BLACK)

#define COLOR_LABEL \
    MAKE_VGA_COLOR(COLOR_LIGHT_GREY, COLOR_BLACK)

#define COLOR_VALUE \
    MAKE_VGA_COLOR(COLOR_LIGHT_GREEN, COLOR_BLACK)

#define COLOR_LOGO \
    MAKE_VGA_COLOR(COLOR_LIGHT_GREY, COLOR_BLACK)


/* =========================================================
   VGA
   ========================================================= */

static inline uint16_t vga_entry(unsigned char uc, uint8_t color)
{
    return (uint16_t)uc | ((uint16_t)color << 8);
}


static volatile uint16_t *const vga_buffer =
    (volatile uint16_t *)VGA_MEMORY;


static int cursor_x = 0;
static int cursor_y = 0;

static uint8_t current_color = COLOR_DEFAULT;


/* =========================================================
   INTERRUPTS
   ========================================================= */

void idt_init(void);
void pic_init(void);


/* =========================================================
   PORT I/O
   ========================================================= */

static inline uint8_t inb(uint16_t port)
{
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}


static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}


/* =========================================================
   MEMORY FUNCTIONS
   ========================================================= */

static void *kmemcpy(
    void *dest,
    const void *src,
    size_t count
)
{
    uint16_t *d = (uint16_t *)dest;
    const uint16_t *s = (const uint16_t *)src;

    for (size_t i = 0; i < count / 2; i++) {
        d[i] = s[i];
    }

    return dest;
}


static void *kmemset16(
    void *dest,
    uint16_t val,
    size_t count
)
{
    uint16_t *d = (uint16_t *)dest;

    for (size_t i = 0; i < count; i++) {
        d[i] = val;
    }

    return dest;
}


/* =========================================================
   VGA CURSOR
   ========================================================= */

void update_cursor(int x, int y)
{
    uint16_t pos =
        (uint16_t)(y * VGA_WIDTH + x);

    outb(0x3D4, 0x0F);
    outb(
        0x3D5,
        (uint8_t)(pos & 0xFF)
    );

    outb(0x3D4, 0x0E);
    outb(
        0x3D5,
        (uint8_t)((pos >> 8) & 0xFF)
    );
}


/* =========================================================
   SCREEN SCROLLING
   ========================================================= */

void scroll_screen(void)
{
    if (cursor_y < VGA_HEIGHT) {
        return;
    }

    size_t line_bytes =
        (VGA_HEIGHT - 1) *
        VGA_WIDTH *
        2;

    kmemcpy(
        (void *)vga_buffer,
        (const void *)(vga_buffer + VGA_WIDTH),
        line_bytes
    );

    uint16_t blank =
        vga_entry(' ', COLOR_DEFAULT);

    kmemset16(
        (void *)(vga_buffer +
            (VGA_HEIGHT - 1) * VGA_WIDTH),
        blank,
        VGA_WIDTH
    );

    cursor_y = VGA_HEIGHT - 1;
}


/* =========================================================
   CLEAR SCREEN
   ========================================================= */

void clear_screen(void)
{
    uint16_t blank =
        vga_entry(' ', COLOR_DEFAULT);

    kmemset16(
        (void *)vga_buffer,
        blank,
        VGA_WIDTH * VGA_HEIGHT
    );

    cursor_x = 0;
    cursor_y = 0;

    update_cursor(
        cursor_x,
        cursor_y
    );
}


/* =========================================================
   PUT CHARACTER
   ========================================================= */

void putchar(char c)
{
    if (c == '\n') {

        cursor_x = 0;
        cursor_y++;

    }
    else if (c == '\r') {

        cursor_x = 0;

    }
    else if (c == '\t') {

        cursor_x =
            (cursor_x + 8) & ~7;

        if (cursor_x >= VGA_WIDTH) {

            cursor_x = 0;
            cursor_y++;
        }

    }
    else if (c == '\b') {

        if (cursor_x > 0) {

            cursor_x--;

            vga_buffer[
                cursor_y * VGA_WIDTH +
                cursor_x
            ] = vga_entry(
                ' ',
                COLOR_DEFAULT
            );
        }

    }
    else if (
        (unsigned char)c >= 32 &&
        (unsigned char)c <= 126
    ) {

        vga_buffer[
            cursor_y * VGA_WIDTH +
            cursor_x
        ] = vga_entry(
            c,
            current_color
        );

        cursor_x++;

        if (cursor_x >= VGA_WIDTH) {

            cursor_x = 0;
            cursor_y++;
        }
    }

    scroll_screen();

    update_cursor(
        cursor_x,
        cursor_y
    );
}


/* =========================================================
   PRINT
   ========================================================= */

void print(const char *text)
{
    for (
        size_t i = 0;
        text[i] != '\0';
        i++
    ) {
        putchar(text[i]);
    }
}


void print_colored(
    const char *text,
    uint8_t color
)
{
    uint8_t previous_color =
        current_color;

    current_color = color;

    print(text);

    current_color = previous_color;
}


/* =========================================================
   STRING FUNCTIONS
   ========================================================= */

int string_equals(
    const char *a,
    const char *b
)
{
    while (*a && (*a == *b)) {
        a++;
        b++;
    }

    return
        *(const unsigned char *)a -
        *(const unsigned char *)b == 0;
}


static char *strtok_space(
    char *str,
    char **saveptr
)
{
    char *token;

    if (str) {
        *saveptr = str;
    }

    token = *saveptr;

    while (*token == ' ') {
        token++;
    }

    if (*token == '\0') {
        *saveptr = token;
        return NULL;
    }

    char *end = token;

    while (
        *end != '\0' &&
        *end != ' '
    ) {
        end++;
    }

    if (*end == '\0') {

        *saveptr = end;

    }
    else {

        *end = '\0';
        *saveptr = end + 1;
    }

    return token;
}


/* =========================================================
   KALKI PROMPT
   ========================================================= */

void print_prompt(void)
{
    print_colored(
        "kalki:~$ ",
        COLOR_PROMPT
    );
}


/* =========================================================
   KALKI FASTFETCH
   ========================================================= */

void print_fetch(void)
{
    print("\n");

    /*
     * =====================================================
     * TYN ASCII LOGO + SYSTEM INFORMATION
     *
     *  _  __     _ _    _ ___
     * | |/ /__ _| | | _(_) |
     * | ' </ _` | | |/ / | |
     * | . \\ (_| | |   <| | |
     * |_|\_\__,_|_|_|\_\_|_|
     *        T Y N
     *
     * =====================================================
     */


    /* LINE 1 */

    print_colored(
        " _  __     _ _    _ ___   ",
        COLOR_LOGO
    );

    print_colored(
        "OS:      ",
        COLOR_LABEL
    );

    print_colored(
        "Kalki OS v0.0.1\n",
        COLOR_VALUE
    );


    /* LINE 2 */

    print_colored(
        "| |/ /__ _| | | _(_) |    ",
        COLOR_LOGO
    );

    print_colored(
        "Kernel:  ",
        COLOR_LABEL
    );

    print_colored(
        "Kalki Monolithic\n",
        COLOR_VALUE
    );


    /* LINE 3 */

    print_colored(
        "| ' </ _` | | |/ / | |    ",
        COLOR_LOGO
    );

    print_colored(
        "Shell:   ",
        COLOR_LABEL
    );

    print_colored(
        "Kalki Shell (vga)\n",
        COLOR_VALUE
    );


    /* LINE 4 */

    print_colored(
        "| . \\ (_| | |   <| | |    ",
        COLOR_LOGO
    );

    print_colored(
        "Info:    ",
        COLOR_LABEL
    );

    print_colored(
        "x86Mode\n",
        COLOR_VALUE
    );


    /* LINE 5 */

    print_colored(
        "|_|\\_\\__,_|_|_|\\_\\_|_|    ",
        COLOR_LOGO
    );

    print_colored(
        "Memory:  ",
        COLOR_LABEL
    );

    print_colored(
        "1MB Reserved (B8000 Text)\n",
        COLOR_VALUE
    );


    /* LINE 6 */

    print_colored(
        "       T Y N\n",
        COLOR_LOGO
    );


    print("\n");
}


/* =========================================================
   REBOOT
   ========================================================= */

void reboot_system(void)
{
    while (inb(0x64) & 0x02);

    outb(0x64, 0xFE);

    while (1) {
        __asm__ volatile ("hlt");
    }
}


/* =========================================================
   COMMAND HISTORY
   ========================================================= */

static char command_history[
    HISTORY_SIZE
][COMMAND_MAX];

static int history_count = 0;
static int history_head = 0;
static int history_cursor = 0;


static void push_history(
    const char *cmd
)
{
    if (cmd[0] == '\0') {
        return;
    }

    size_t i = 0;

    while (
        cmd[i] != '\0' &&
        i < COMMAND_MAX - 1
    ) {
        command_history[
            history_head
        ][i] = cmd[i];

        i++;
    }

    command_history[
        history_head
    ][i] = '\0';

    history_head =
        (history_head + 1) %
        HISTORY_SIZE;

    if (
        history_count <
        HISTORY_SIZE
    ) {
        history_count++;
    }

    history_cursor =
        history_count;
}


/* =========================================================
   COMMAND EXECUTION
   ========================================================= */

static void execute_command(
    char *cmd_line
)
{
    char *saveptr;

    char *cmd =
        strtok_space(
            cmd_line,
            &saveptr
        );

    if (!cmd) {
        return;
    }


    /* HELP */

    if (
        string_equals(
            cmd,
            "help"
        )
    ) {

        print(
            "Commands: fetch, help, clear, "
            "echo, history, reboot\n"
        );
    }


    /* FETCH */

    else if (
        string_equals(cmd, "fetch") ||
        string_equals(cmd, "neofetch") ||
        string_equals(cmd, "fastfetch")
    ) {

        print_fetch();
    }


    /* CLEAR */

    else if (
        string_equals(
            cmd,
            "clear"
        )
    ) {

        clear_screen();

        return;
    }


    /* ECHO */

    else if (
        string_equals(
            cmd,
            "echo"
        )
    ) {

        char *arg =
            strtok_space(
                NULL,
                &saveptr
            );

        if (arg) {

            print(arg);

            while (
                (arg =
                    strtok_space(
                        NULL,
                        &saveptr
                    ))
                != NULL
            ) {

                putchar(' ');
                print(arg);
            }
        }

        print("\n");
    }


    /* HISTORY */

    else if (
        string_equals(
            cmd,
            "history"
        )
    ) {

        for (
            int i = 0;
            i < history_count;
            i++
        ) {

            int idx =
                (
                    history_head -
                    history_count +
                    i +
                    HISTORY_SIZE
                ) % HISTORY_SIZE;

            print(
                command_history[idx]
            );

            print("\n");
        }
    }


    /* REBOOT */

    else if (
        string_equals(
            cmd,
            "reboot"
        )
    ) {

        reboot_system();
    }


    /* UNKNOWN COMMAND */

    else {

        print_colored(
            "command not found: ",
            COLOR_ERROR
        );

        print(cmd);

        print("\n");
    }
}


/* =========================================================
   COMMAND BUFFER
   ========================================================= */

static char command_buf[
    COMMAND_MAX
];

static int command_len = 0;


/* =========================================================
   KEYBOARD SCANCODE MAP
   ========================================================= */

static const char scancode_ascii_map[128] = {

    0,
    27,

    '1', '2', '3', '4',
    '5', '6', '7', '8',
    '9', '0', '-', '=',

    '\b',

    '\t',

    'q', 'w', 'e', 'r',
    't', 'y', 'u', 'i',
    'o', 'p', '[', ']',

    '\n',

    0,

    'a', 's', 'd', 'f',
    'g', 'h', 'j', 'k',
    'l', ';', '\'', '`',

    0,

    '\\',

    'z', 'x', 'c', 'v',
    'b', 'n', 'm', ',',
    '.', '/', 0, '*',
    0, ' '
};


/* =========================================================
   LOAD HISTORY ENTRY
   ========================================================= */

static void load_history_entry(
    int index
)
{
    /*
     * Erase current command.
     */

    while (command_len > 0) {

        command_len--;

        putchar('\b');
    }


    if (
        index < 0 ||
        index >= history_count
    ) {
        return;
    }


    int real_idx =
        (
            history_head -
            history_count +
            index +
            HISTORY_SIZE
        ) % HISTORY_SIZE;


    const char *entry =
        command_history[real_idx];


    int i = 0;

    while (
        entry[i] != '\0' &&
        i < COMMAND_MAX - 1
    ) {

        command_buf[i] =
            entry[i];

        putchar(entry[i]);

        i++;
    }

    command_len = i;
}


/* =========================================================
   KEYBOARD ISR
   ========================================================= */

void keyboard_isr(void)
{
    static int is_extended = 0;

    uint8_t scancode =
        inb(0x60);


    /* EXTENDED KEY */

    if (scancode == 0xE0) {

        is_extended = 1;

        return;
    }


    /* KEY RELEASE */

    if (scancode & 0x80) {

        is_extended = 0;

        return;
    }


    /* ARROW KEYS */

    if (is_extended) {

        is_extended = 0;


        /* UP */

        if (scancode == 0x48) {

            if (history_cursor > 0) {

                history_cursor--;

                load_history_entry(
                    history_cursor
                );
            }
        }


        /* DOWN */

        else if (scancode == 0x50) {

            if (
                history_cursor <
                history_count - 1
            ) {

                history_cursor++;

                load_history_entry(
                    history_cursor
                );

            }
            else if (
                history_cursor ==
                history_count - 1
            ) {

                history_cursor++;

                load_history_entry(-1);
            }
        }

        return;
    }


    /* SCANCODE TO ASCII */

    char c =
        (scancode < 128)
        ? scancode_ascii_map[scancode]
        : 0;


    /* BACKSPACE */

    if (c == '\b') {

        if (command_len > 0) {

            command_len--;

            putchar('\b');
        }
    }


    /* ENTER */

    else if (c == '\n') {

        command_buf[
            command_len
        ] = '\0';

        putchar('\n');


        push_history(
            command_buf
        );


        execute_command(
            command_buf
        );


        command_len = 0;

        print_prompt();
    }


    /* NORMAL CHARACTER */

    else if (
        c >= 32 &&
        c <= 126
    ) {

        if (
            command_len <
            COMMAND_MAX - 1
        ) {

            command_buf[
                command_len++
            ] = c;

            putchar(c);
        }
    }
}


/* =========================================================
   KERNEL MAIN
   ========================================================= */

void kernel_main(void)
{
    clear_screen();

    pic_init();

    idt_init();

    __asm__ volatile ("sti");


    /* KALKI FASTFETCH */

    print_fetch();


    /* SHELL PROMPT */

    print_prompt();


    /* KERNEL IDLE LOOP */

    while (1) {

        __asm__ volatile ("hlt");
    }
}
