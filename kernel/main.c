#include <stdint.h>
#include <stddef.h>

/* =========================================================
   KALKI OS v0.0.2
   Minimal x86 VGA Monolithic Kernel / Shell
   ========================================================= */

#define VGA_WIDTH       80
#define VGA_HEIGHT      25
#define VGA_MEMORY      0xB8000

#define COMMAND_MAX     128
#define HISTORY_SIZE    8

#define KERNEL_VERSION  "0.0.2"
#define KERNEL_NAME     "Kalki Monolithic"
#define SHELL_NAME      "Kalki Shell (vga)"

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

#define COLOR_WARNING \
    MAKE_VGA_COLOR(COLOR_LIGHT_BROWN, COLOR_BLACK)

#define COLOR_INFO \
    MAKE_VGA_COLOR(COLOR_LIGHT_CYAN, COLOR_BLACK)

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
   These are supplied by your IDT/PIC implementation.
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
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    for (size_t i = 0; i < count; i++) {
        d[i] = s[i];
    }

    return dest;
}


static void *kmemmove(
    void *dest,
    const void *src,
    size_t count
)
{
    uint8_t *d = (uint8_t *)dest;
    const uint8_t *s = (const uint8_t *)src;

    if (d == s) {
        return dest;
    }

    if (d < s) {
        for (size_t i = 0; i < count; i++) {
            d[i] = s[i];
        }
    } else {
        for (size_t i = count; i > 0; i--) {
            d[i - 1] = s[i - 1];
        }
    }

    return dest;
}


static void *kmemset(
    void *dest,
    uint8_t value,
    size_t count
)
{
    uint8_t *d = (uint8_t *)dest;

    for (size_t i = 0; i < count; i++) {
        d[i] = value;
    }

    return dest;
}


static void *kmemset16(
    void *dest,
    uint16_t value,
    size_t count
)
{
    uint16_t *d = (uint16_t *)dest;

    for (size_t i = 0; i < count; i++) {
        d[i] = value;
    }

    return dest;
}


static size_t kstrlen(const char *str)
{
    size_t len = 0;

    while (str[len] != '\0') {
        len++;
    }

    return len;
}


static int string_equals(
    const char *a,
    const char *b
)
{
    while (*a && *a == *b) {
        a++;
        b++;
    }

    return ((unsigned char)*a == (unsigned char)*b);
}


static int string_starts_with(
    const char *str,
    const char *prefix
)
{
    while (*prefix) {
        if (*str != *prefix) {
            return 0;
        }

        str++;
        prefix++;
    }

    return 1;
}


/* =========================================================
   INTEGER → STRING
   ========================================================= */

static void uint_to_string(
    uint32_t value,
    char *buffer
)
{
    char temp[16];
    int i = 0;
    int j = 0;

    if (value == 0) {
        buffer[0] = '0';
        buffer[1] = '\0';
        return;
    }

    while (value > 0) {
        temp[i++] = (char)('0' + (value % 10));
        value /= 10;
    }

    while (i > 0) {
        buffer[j++] = temp[--i];
    }

    buffer[j] = '\0';
}


static void uint_to_hex(
    uint32_t value,
    char *buffer
)
{
    static const char hex[] = "0123456789ABCDEF";

    buffer[0] = '0';
    buffer[1] = 'x';

    buffer[2] = hex[(value >> 28) & 0xF];
    buffer[3] = hex[(value >> 24) & 0xF];
    buffer[4] = hex[(value >> 20) & 0xF];
    buffer[5] = hex[(value >> 16) & 0xF];
    buffer[6] = hex[(value >> 12) & 0xF];
    buffer[7] = hex[(value >> 8) & 0xF];
    buffer[8] = hex[(value >> 4) & 0xF];
    buffer[9] = hex[value & 0xF];

    buffer[10] = '\0';
}


/* =========================================================
   VGA CURSOR
   ========================================================= */

static void update_cursor(
    int x,
    int y
)
{
    uint16_t pos;

    if (x < 0) {
        x = 0;
    }

    if (x >= VGA_WIDTH) {
        x = VGA_WIDTH - 1;
    }

    if (y < 0) {
        y = 0;
    }

    if (y >= VGA_HEIGHT) {
        y = VGA_HEIGHT - 1;
    }

    pos = (uint16_t)(y * VGA_WIDTH + x);

    outb(0x3D4, 0x0F);
    outb(0x3D5, (uint8_t)(pos & 0xFF));

    outb(0x3D4, 0x0E);
    outb(0x3D5, (uint8_t)((pos >> 8) & 0xFF));
}


/* =========================================================
   SCREEN SCROLLING
   ========================================================= */

static void scroll_screen(void)
{
    if (cursor_y < VGA_HEIGHT) {
        return;
    }

    kmemmove(
        (void *)vga_buffer,
        (const void *)(vga_buffer + VGA_WIDTH),
        (VGA_HEIGHT - 1) * VGA_WIDTH * sizeof(uint16_t)
    );

    uint16_t blank = vga_entry(' ', COLOR_DEFAULT);

    kmemset16(
        (void *)(vga_buffer +
            (VGA_HEIGHT - 1) * VGA_WIDTH),
        blank,
        VGA_WIDTH
    );

    cursor_y = VGA_HEIGHT - 1;
}

static void scroll_terminal_window(int direction)
{
    if (direction < 0) {
        if (cursor_y > 0) {
            cursor_y--;
        }
    } else if (direction > 0) {
        if (cursor_y < VGA_HEIGHT - 1) {
            cursor_y++;
        }
    }

    update_cursor(cursor_x, cursor_y);
}


/* =========================================================
   CLEAR SCREEN
   ========================================================= */

static void clear_screen(void)
{
    uint16_t blank = vga_entry(' ', COLOR_DEFAULT);

    kmemset16(
        (void *)vga_buffer,
        blank,
        VGA_WIDTH * VGA_HEIGHT
    );

    cursor_x = 0;
    cursor_y = 0;

    update_cursor(cursor_x, cursor_y);
}


/* =========================================================
   PUT CHARACTER
   ========================================================= */

static void putchar(char c)
{
    if (c == '\n') {

        cursor_x = 0;
        cursor_y++;

    } else if (c == '\r') {

        cursor_x = 0;

    } else if (c == '\t') {

        cursor_x = (cursor_x + 8) & ~7;

        if (cursor_x >= VGA_WIDTH) {
            cursor_x = 0;
            cursor_y++;
        }

    } else if (c == '\b') {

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

    } else if (
        (unsigned char)c >= 32 &&
        (unsigned char)c <= 126
    ) {

        vga_buffer[
            cursor_y * VGA_WIDTH +
            cursor_x
        ] = vga_entry(
            (unsigned char)c,
            current_color
        );

        cursor_x++;

        if (cursor_x >= VGA_WIDTH) {
            cursor_x = 0;
            cursor_y++;
        }
    }

    scroll_screen();

    update_cursor(cursor_x, cursor_y);
}


/* =========================================================
   PRINT
   ========================================================= */

static void print(const char *text)
{
    for (size_t i = 0; text[i] != '\0'; i++) {
        putchar(text[i]);
    }
}


static void print_colored(
    const char *text,
    uint8_t color
)
{
    uint8_t previous_color = current_color;

    current_color = color;

    print(text);

    current_color = previous_color;
}


/* =========================================================
   PRINT INTEGER
   ========================================================= */

static void print_uint(uint32_t value)
{
    char buffer[16];

    uint_to_string(value, buffer);

    print(buffer);
}


static void print_hex(uint32_t value)
{
    char buffer[12];

    uint_to_hex(value, buffer);

    print(buffer);
}


/* =========================================================
   KERNEL LOG
   ========================================================= */

#define LOG_SIZE 32
#define LOG_LINE 80

static char kernel_log[LOG_SIZE][LOG_LINE];

static uint32_t log_count = 0;


static void klog(const char *message)
{
    size_t i;

    if (log_count < LOG_SIZE) {

        i = 0;

        while (
            message[i] != '\0' &&
            i < LOG_LINE - 1
        ) {
            kernel_log[log_count][i] =
                message[i];

            i++;
        }

        kernel_log[log_count][i] = '\0';

        log_count++;

    } else {

        for (i = 1; i < LOG_SIZE; i++) {

            kmemcpy(
                kernel_log[i - 1],
                kernel_log[i],
                LOG_LINE
            );
        }

        i = 0;

        while (
            message[i] != '\0' &&
            i < LOG_LINE - 1
        ) {
            kernel_log[LOG_SIZE - 1][i] =
                message[i];

            i++;
        }

        kernel_log[LOG_SIZE - 1][i] = '\0';
    }
}


/* =========================================================
   PIT TIMER
   ========================================================= */

#define PIT_FREQUENCY 100

static volatile uint32_t timer_ticks = 0;


static void pit_init(void)
{
    uint32_t divisor =
        1193182 / PIT_FREQUENCY;

    /*
     * Channel 0
     * Access mode: low byte/high byte
     * Mode 3: square wave
     */
    outb(0x43, 0x36);

    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));

    klog("PIT timer initialized");
}


/*
 * Connect this function to IRQ0 in your IDT.
 */
void timer_isr(void)
{
    timer_ticks++;
}


/* =========================================================
   UPTIME
   ========================================================= */

static void print_two_digits(uint32_t value)
{
    putchar((char)('0' + ((value / 10) % 10)));
    putchar((char)('0' + (value % 10)));
}


static void print_uptime(void)
{
    uint32_t seconds =
        timer_ticks / PIT_FREQUENCY;

    uint32_t hours =
        seconds / 3600;

    uint32_t minutes =
        (seconds % 3600) / 60;

    uint32_t secs =
        seconds % 60;

    print("Uptime: ");

    print_two_digits(hours);
    putchar(':');

    print_two_digits(minutes);
    putchar(':');

    print_two_digits(secs);

    print("\n");
}


/* =========================================================
   CPU INFORMATION
   ========================================================= */

static void cpuid(
    uint32_t code,
    uint32_t *eax,
    uint32_t *ebx,
    uint32_t *ecx,
    uint32_t *edx
)
{
    __asm__ volatile (
        "cpuid"
        : "=a"(*eax),
          "=b"(*ebx),
          "=c"(*ecx),
          "=d"(*edx)
        : "a"(code)
    );
}


static void cpu_vendor(char *buffer)
{
    uint32_t eax;
    uint32_t ebx;
    uint32_t ecx;
    uint32_t edx;

    cpuid(
        0,
        &eax,
        &ebx,
        &ecx,
        &edx
    );

    buffer[0]  = (char)(ebx & 0xFF);
    buffer[1]  = (char)((ebx >> 8) & 0xFF);
    buffer[2]  = (char)((ebx >> 16) & 0xFF);
    buffer[3]  = (char)((ebx >> 24) & 0xFF);

    buffer[4]  = (char)(edx & 0xFF);
    buffer[5]  = (char)((edx >> 8) & 0xFF);
    buffer[6]  = (char)((edx >> 16) & 0xFF);
    buffer[7]  = (char)((edx >> 24) & 0xFF);

    buffer[8]  = (char)(ecx & 0xFF);
    buffer[9]  = (char)((ecx >> 8) & 0xFF);
    buffer[10] = (char)((ecx >> 16) & 0xFF);
    buffer[11] = (char)((ecx >> 24) & 0xFF);

    buffer[12] = '\0';
}


static void print_cpu(void)
{
    char vendor[13];

    cpu_vendor(vendor);

    print("\n");
    print_colored(
        "CPU\n",
        COLOR_INFO
    );

    print(
        "----------------\n"
    );

    print("Vendor:   ");

    print_colored(
        vendor,
        COLOR_VALUE
    );

    print("\n");

    print("CPUID:    ");

    print_colored(
        "supported\n",
        COLOR_VALUE
    );
}


/* =========================================================
   MEMORY INFORMATION
   ========================================================= */

/*
 * This is intentionally basic until a real physical
 * memory manager is added.
 */

static void print_memory(void)
{
    print("\n");

    print_colored(
        "Memory\n",
        COLOR_INFO
    );

    print(
        "----------------\n"
    );

    print("VGA:       ");
    print_hex(VGA_MEMORY);
    print("\n");

    print("VGA Size:  ");
    print_uint(
        VGA_WIDTH *
        VGA_HEIGHT *
        sizeof(uint16_t)
    );

    print(" bytes\n");

    print("Reserved:  ");
    print("1 MB\n");

    print("Manager:   ");
    print_colored(
        "not initialized\n",
        COLOR_WARNING
    );
}


/* =========================================================
   KALKI PROMPT
   ========================================================= */

static void print_prompt(void)
{
    print_colored(
        "kalki:~$ ",
        COLOR_PROMPT
    );
}


/* =========================================================
   KALKI FASTFETCH
   ========================================================= */

static void print_fetch(void)
{
    print("\n");

    print_colored(
        " _  __     _ _    _ ___   ",
        COLOR_LOGO
    );

    print_colored(
        "OS:       ",
        COLOR_LABEL
    );

    print_colored(
        "Kalki OS v" KERNEL_VERSION "\n",
        COLOR_VALUE
    );


    print_colored(
        "| |/ /__ _| | | _( ) |    ",
        COLOR_LOGO
    );

    print_colored(
        "Kernel:   ",
        COLOR_LABEL
    );

    print_colored(
        KERNEL_NAME "\n",
        COLOR_VALUE
    );


    print_colored(
        "| ' </ _` | | |/ / | |    ",
        COLOR_LOGO
    );

    print_colored(
        "Shell:    ",
        COLOR_LABEL
    );

    print_colored(
        SHELL_NAME "\n",
        COLOR_VALUE
    );


    print_colored(
        "| . \\ (_| | |   <| | |    ",
        COLOR_LOGO
    );

    print_colored(
        "Arch:     ",
        COLOR_LABEL
    );

    print_colored(
        "x86\n",
        COLOR_VALUE
    );


    print_colored(
        "|_|\\_\\__,_|_|_|\\_\\_|_|    ",
        COLOR_LOGO
    );

    print_colored(
        "Display:  ",
        COLOR_LABEL
    );

    print_colored(
        "VGA 80x25\n",
        COLOR_VALUE
    );


    print_colored(
        "       T Y N\n",
        COLOR_LOGO
    );

    print("\n");
}


/* =========================================================
   REBOOT
   ========================================================= */

static void reboot_system(void)
{
    print("\n");

    print_colored(
        "Rebooting Kalki OS...\n",
        COLOR_WARNING
    );

    while (inb(0x64) & 0x02) {
    }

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

/*
 * history_cursor:
 *
 * history_count = position after newest entry.
 *
 * Example:
 *
 * history:
 *   0 command
 *   1 command
 *   2 command
 *
 * cursor = 3 means blank/current line
 */

static int history_cursor = 0;


/* =========================================================
   HISTORY HELPERS
   ========================================================= */

static int history_index(int logical_index)
{
    return (
        history_head -
        history_count +
        logical_index +
        HISTORY_SIZE
    ) % HISTORY_SIZE;
}


static void push_history(const char *cmd)
{
    size_t i;

    if (cmd[0] == '\0') {
        history_cursor = history_count;
        return;
    }

    /*
     * Don't store duplicate consecutive commands.
     */
    if (history_count > 0) {

        int last =
            history_index(history_count - 1);

        if (string_equals(
            command_history[last],
            cmd
        )) {
            history_cursor = history_count;
            return;
        }
    }

    i = 0;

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

    if (history_count < HISTORY_SIZE) {
        history_count++;
    }

    history_cursor = history_count;
}


/* =========================================================
   COMMAND BUFFER
   ========================================================= */

static char command_buf[
    COMMAND_MAX
];

static int command_len = 0;
static int command_cursor = 0;


/* =========================================================
   SHELL LINE REDRAW
   ========================================================= */

/*
 * The shell prompt is always located immediately before
 * the current command.
 *
 * We redraw the command from its beginning rather than
 * trying to maintain VGA characters individually.
 */

static int command_screen_start_x = 0;
static int command_screen_start_y = 0;


static void save_command_position(void)
{
    command_screen_start_x = cursor_x;
    command_screen_start_y = cursor_y;
}


static void clear_line_range(
    int start_x,
    int start_y,
    int length
)
{
    int x = start_x;
    int y = start_y;

    if (length <= 0) {
        return;
    }

    for (int i = 0; i < length; i++) {
        int screen_x = x + i;

        if (screen_x >= VGA_WIDTH) {
            screen_x = 0;
            y++;
        }

        if (y >= VGA_HEIGHT) {
            y = VGA_HEIGHT - 1;
            break;
        }

        vga_buffer[y * VGA_WIDTH + screen_x] =
            vga_entry(' ', COLOR_DEFAULT);
    }
}


static void erase_command_line(void)
{
    int length = command_len;

    if (length > VGA_WIDTH - command_screen_start_x) {
        length = VGA_WIDTH - command_screen_start_x;
    }

    clear_line_range(
        command_screen_start_x,
        command_screen_start_y,
        length
    );

    update_cursor(
        command_screen_start_x,
        command_screen_start_y
    );
}


static void redraw_command(void)
{
    int old_color = current_color;
    int max_line_width = VGA_WIDTH - command_screen_start_x;

    if (max_line_width < 1) {
        max_line_width = 1;
    }

    clear_line_range(
        command_screen_start_x,
        command_screen_start_y,
        max_line_width
    );

    current_color = COLOR_DEFAULT;

    for (int i = 0; i < command_len && i < max_line_width; i++) {
        int x = command_screen_start_x + i;

        if (x >= VGA_WIDTH) {
            break;
        }

        vga_buffer[
            command_screen_start_y * VGA_WIDTH + x
        ] = vga_entry(
            (unsigned char)command_buf[i],
            current_color
        );
    }

    cursor_x = command_screen_start_x;
    cursor_y = command_screen_start_y;

    int visible_cursor = command_cursor;

    if (visible_cursor > max_line_width) {
        visible_cursor = max_line_width;
    }

    cursor_x += visible_cursor;

    if (cursor_x >= VGA_WIDTH) {
        cursor_x = VGA_WIDTH - 1;
    }

    current_color = (uint8_t)old_color;

    update_cursor(cursor_x, cursor_y);
}


/* =========================================================
   COMMAND EDITING
   ========================================================= */

static void command_insert_char(char c)
{
    int max_line_width = VGA_WIDTH - command_screen_start_x;

    if (max_line_width < 1) {
        max_line_width = 1;
    }

    if (command_len >= COMMAND_MAX - 1) {
        return;
    }

    if (command_cursor >= max_line_width) {
        return;
    }

    for (
        int i = command_len;
        i > command_cursor;
        i--
    ) {
        command_buf[i] =
            command_buf[i - 1];
    }

    command_buf[command_cursor] = c;

    command_len++;
    command_cursor++;

    redraw_command();
}


static void command_backspace(void)
{
    if (command_cursor <= 0) {
        return;
    }

    for (
        int i = command_cursor - 1;
        i < command_len - 1;
        i++
    ) {
        command_buf[i] =
            command_buf[i + 1];
    }

    command_len--;
    command_cursor--;

    command_buf[command_len] = '\0';

    redraw_command();
}


static void command_delete(void)
{
    if (command_cursor >= command_len) {
        return;
    }

    for (
        int i = command_cursor;
        i < command_len - 1;
        i++
    ) {
        command_buf[i] =
            command_buf[i + 1];
    }

    command_len--;

    command_buf[command_len] = '\0';

    redraw_command();
}


static void command_move_left(void)
{
    if (command_cursor > 0) {
        command_cursor--;
        redraw_command();
    }
}


static void command_move_right(void)
{
    if (command_cursor < command_len) {
        command_cursor++;
        redraw_command();
    }
}


static void command_move_home(void)
{
    command_cursor = 0;

    redraw_command();
}


static void command_move_end(void)
{
    command_cursor = command_len;

    redraw_command();
}


static void command_clear(void)
{
    command_len = 0;
    command_cursor = 0;

    command_buf[0] = '\0';

    redraw_command();
}


/* =========================================================
   LOAD HISTORY ENTRY
   ========================================================= */

static void load_history_entry(int index)
{
    if (
        index < 0 ||
        index >= history_count
    ) {
        command_clear();
        return;
    }

    int real_idx =
        history_index(index);

    size_t i = 0;

    while (
        command_history[real_idx][i] != '\0' &&
        i < COMMAND_MAX - 1
    ) {
        command_buf[i] =
            command_history[real_idx][i];

        i++;
    }

    command_buf[i] = '\0';

    command_len = (int)i;
    command_cursor = command_len;

    redraw_command();
}


/* =========================================================
   HISTORY UP / DOWN
   ========================================================= */

static void history_up(void)
{
    if (history_count == 0) {
        return;
    }

    if (history_cursor > 0) {
        history_cursor--;

        load_history_entry(
            history_cursor
        );
    }
}


static void history_down(void)
{
    if (history_count == 0) {
        return;
    }

    if (
        history_cursor <
        history_count - 1
    ) {

        history_cursor++;

        load_history_entry(
            history_cursor
        );

    } else if (
        history_cursor ==
        history_count - 1
    ) {

        history_cursor =
            history_count;

        command_clear();
    }
}


/* =========================================================
   SIMPLE SPACE TOKENIZER
   ========================================================= */

static char *strtok_space(
    char *str,
    char **saveptr
)
{
    char *token;
    char *end;

    if (str != NULL) {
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

    end = token;

    while (
        *end != '\0' &&
        *end != ' '
    ) {
        end++;
    }

    if (*end == '\0') {
        *saveptr = end;
    } else {
        *end = '\0';
        *saveptr = end + 1;
    }

    return token;
}


/* =========================================================
   HISTORY COMMAND
   ========================================================= */

static void command_history_print(void)
{
    for (int i = 0; i < history_count; i++) {

        int idx = history_index(i);

        print("  ");

        print_uint((uint32_t)(i + 1));

        print("  ");

        print(command_history[idx]);

        print("\n");
    }
}


/* =========================================================
   HELP
   ========================================================= */

static void command_help(void)
{
    print("\n");

    print_colored(
        "Kalki Shell Commands\n",
        COLOR_INFO
    );

    print(
        "------------------------------\n"
    );

    print_colored(
        "System:\n",
        COLOR_LABEL
    );

    print(
        "  fetch       Show system information\n"
        "  fastfetch   Show system information\n"
        "  neofetch    Show system information\n"
        "  version     Show OS version\n"
        "  ver         Show OS version\n"
        "  uname       Show system name\n"
        "  uptime      Show system uptime\n"
        "  cpu         Show CPU information\n"
        "  mem         Show memory information\n"
        "  dmesg       Show kernel log\n"
    );

    print_colored(
        "\nShell:\n",
        COLOR_LABEL
    );

    print(
        "  help        Show this help\n"
        "  ?           Show this help\n"
        "  clear       Clear screen\n"
        "  cls         Clear screen\n"
        "  echo        Print text\n"
        "  history     Show command history\n"
    );

    print_colored(
        "\nSystem Control:\n",
        COLOR_LABEL
    );

    print(
        "  reboot      Restart Kalki OS\n"
    );

    print("\n");

    print("\n");
}


/* =========================================================
   VERSION
   ========================================================= */

static void command_version(void)
{
    print("\n");

    print_colored(
        "Kalki OS v" KERNEL_VERSION "\n",
        COLOR_VALUE
    );

    print(
        "Kernel:     " KERNEL_NAME "\n"
        "Shell:      " SHELL_NAME "\n"
        "Architecture: x86\n"
        "Display:    VGA Text Mode\n"
    );

    print("\n");
}


/* =========================================================
   UNAME
   ========================================================= */

static void command_uname(void)
{
    print(
        "Kalki OS "
    );

    print_colored(
        "x86\n",
        COLOR_VALUE
    );
}


/* =========================================================
   DMESG
   ========================================================= */

static void command_dmesg(void)
{
    print("\n");

    print_colored(
        "Kalki Kernel Log\n",
        COLOR_INFO
    );

    print(
        "------------------------------\n"
    );

    if (log_count == 0) {

        print_colored(
            "No kernel messages.\n",
            COLOR_WARNING
        );

        return;
    }

    for (uint32_t i = 0; i < log_count; i++) {

        print("[");

        if (i < 10) {
            putchar('0');
        }

        print_uint(i);

        print("] ");

        print(kernel_log[i]);

        print("\n");
    }
}


/* =========================================================
   ECHO
   ========================================================= */

static void command_echo(
    char *arg,
    char **saveptr
)
{
    if (arg == NULL) {
        print("\n");
        return;
    }

    print(arg);

    while (
        (arg = strtok_space(
            NULL,
            saveptr
        )) != NULL
    ) {
        putchar(' ');
        print(arg);
    }

    print("\n");
}


/* =========================================================
   COMMAND EXECUTION
   ========================================================= */

static void execute_command(
    char *cmd_line
)
{
    char *saveptr = NULL;

    char *cmd =
        strtok_space(
            cmd_line,
            &saveptr
        );

    if (cmd == NULL) {
        return;
    }


    /* HELP */

    if (
        string_equals(cmd, "help") ||
        string_equals(cmd, "?")
    ) {

        command_help();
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
        string_equals(cmd, "clear") ||
        string_equals(cmd, "cls")
    ) {

        clear_screen();
    }


    /* VERSION */

    else if (
        string_equals(cmd, "version") ||
        string_equals(cmd, "ver")
    ) {

        command_version();
    }


    /* UNAME */

    else if (
        string_equals(cmd, "uname")
    ) {

        command_uname();
    }


    /* UPTIME */

    else if (
        string_equals(cmd, "uptime")
    ) {

        print_uptime();
    }


    /* CPU */

    else if (
        string_equals(cmd, "cpu")
    ) {

        print_cpu();
    }


    /* MEMORY */

    else if (
        string_equals(cmd, "mem") ||
        string_equals(cmd, "memory")
    ) {

        print_memory();
    }


    /* DMESG */

    else if (
        string_equals(cmd, "dmesg")
    ) {

        command_dmesg();
    }


    /* ECHO */

    else if (
        string_equals(cmd, "echo")
    ) {

        char *arg =
            strtok_space(
                NULL,
                &saveptr
            );

        command_echo(
            arg,
            &saveptr
        );
    }


    /* HISTORY */

    else if (
        string_equals(cmd, "history")
    ) {

        command_history_print();
    }


    /* REBOOT */

    else if (
        string_equals(cmd, "reboot")
    ) {

        reboot_system();
    }


    /* UNKNOWN */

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
   KEYBOARD STATE
   ========================================================= */

static int shift_left = 0;
static int shift_right = 0;

static int caps_lock = 0;
static int ctrl_pressed = 0;
static int alt_pressed = 0;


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

    0,

    ' '
};


/* =========================================================
   SHIFTED SCANCODES
   ========================================================= */

static char shift_character(
    uint8_t scancode,
    char normal
)
{
    switch (scancode) {

        case 0x02: return '!';
        case 0x03: return '@';
        case 0x04: return '#';
        case 0x05: return '$';
        case 0x06: return '%';
        case 0x07: return '^';
        case 0x08: return '&';
        case 0x09: return '*';
        case 0x0A: return '(';
        case 0x0B: return ')';
        case 0x0C: return '_';
        case 0x0D: return '+';

        case 0x1A: return '{';
        case 0x1B: return '}';

        case 0x27: return ':';
        case 0x28: return '"';

        case 0x29: return '~';

        case 0x2B: return '|';

        case 0x33: return '<';
        case 0x34: return '>';
        case 0x35: return '?';

        default:
            return normal;
    }
}


/* =========================================================
   KEYBOARD CHARACTER
   ========================================================= */

static char keyboard_translate(
    uint8_t scancode
)
{
    if (scancode >= 128) {
        return 0;
    }

    char c =
        scancode_ascii_map[scancode];

    if (c == 0) {
        return 0;
    }

    int shift =
        shift_left ||
        shift_right;

    /*
     * Letters.
     */
    if (
        c >= 'a' &&
        c <= 'z'
    ) {

        if (shift ^ caps_lock) {
            c = (char)(c - 'a' + 'A');
        }

        return c;
    }

    /*
     * Numbers/symbols.
     */
    if (shift) {
        c = shift_character(
            scancode,
            c
        );
    }

    return c;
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

        uint8_t released =
            scancode & 0x7F;

        if (released == 0x2A) {
            shift_left = 0;
        }

        else if (released == 0x36) {
            shift_right = 0;
        }

        else if (released == 0x1D) {
            ctrl_pressed = 0;
        }

        else if (released == 0x38) {
            alt_pressed = 0;
        }

        is_extended = 0;

        return;
    }


    /* MODIFIER KEYS */

    if (scancode == 0x2A) {

        shift_left = 1;
        return;
    }

    if (scancode == 0x36) {

        shift_right = 1;
        return;
    }

    if (scancode == 0x1D) {

        ctrl_pressed = 1;
        return;
    }

    if (scancode == 0x38) {

        alt_pressed = 1;
        return;
    }


    /* CAPS LOCK */

    if (scancode == 0x3A) {

        caps_lock = !caps_lock;

        return;
    }


    /* =====================================================
       EXTENDED KEYS
       ===================================================== */

    if (is_extended) {

        is_extended = 0;


        /* UP: scroll terminal upward */

        if (scancode == 0x48) {

            scroll_terminal_window(-1);

            return;
        }


        /* DOWN: scroll terminal downward */

        if (scancode == 0x50) {

            scroll_terminal_window(1);

            return;
        }


        /* LEFT */

        if (scancode == 0x4B) {

            command_move_left();

            return;
        }


        /* RIGHT */

        if (scancode == 0x4D) {

            command_move_right();

            return;
        }


        /* HOME */

        if (scancode == 0x47) {

            command_move_home();

            return;
        }


        /* END */

        if (scancode == 0x4F) {

            command_move_end();

            return;
        }


        /* PAGE UP */

        if (scancode == 0x49) {

            scroll_terminal_window(-1);

            return;
        }


        /* PAGE DOWN */

        if (scancode == 0x51) {

            scroll_terminal_window(1);

            return;
        }


        /* DELETE */

        if (scancode == 0x53) {

            command_delete();

            return;
        }


        return;
    }


    /* =====================================================
       CTRL + L
       ===================================================== */

    if (
        ctrl_pressed &&
        (scancode == 0x26)
    ) {

        clear_screen();

        print_prompt();

        save_command_position();

        redraw_command();

        return;
    }


    /* =====================================================
       NORMAL ASCII
       ===================================================== */

    char c =
        keyboard_translate(scancode);


    if (c == 0) {
        return;
    }


    /* BACKSPACE */

    if (c == '\b') {

        command_backspace();

        return;
    }


    /* ENTER */

    if (c == '\n') {

        command_buf[command_len] =
            '\0';

        /*
         * Put the cursor at the end before
         * executing.
         */
        command_cursor = command_len;

        redraw_command();

        putchar('\n');

        push_history(
            command_buf
        );

        execute_command(
            command_buf
        );

        command_len = 0;
        command_cursor = 0;

        command_buf[0] = '\0';

        print_prompt();

        save_command_position();

        return;
    }


    /* NORMAL CHARACTER */

    if (
        c >= 32 &&
        c <= 126
    ) {

        command_insert_char(c);
    }
}


/* =========================================================
   KERNEL INITIALIZATION LOG
   ========================================================= */

static void kernel_log_init(void)
{
    klog("Kalki kernel starting");
    klog("VGA text mode initialized");
    klog("Command buffer initialized");
    klog("Keyboard subsystem initialized");
}


/* =========================================================
   KERNEL MAIN
   ========================================================= */

void kernel_main(void)
{
    /*
     * VGA
     */
    clear_screen();

    kernel_log_init();

    /*
     * Interrupt controller.
     */
    klog("Initializing PIC");

    pic_init();

    /*
     * Interrupt descriptor table.
     */
    klog("Initializing IDT");

    idt_init();

    /*
     * Timer.
     */
    pit_init();

    klog("Interrupts enabled");

    /*
     * Enable interrupts.
     */
    __asm__ volatile ("sti");


    /*
     * Startup screen.
     */
    print_fetch();

    print_prompt();

    save_command_position();


    /*
     * Kernel idle loop.
     */
    while (1) {

        __asm__ volatile (
            "hlt"
        );
    }
}