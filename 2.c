#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 9
#define UNASSIGNED 0
#define MAX_UNDO 200

typedef unsigned short us;

typedef struct
{
    int grid[N][N];
    us pencil[N][N];
    int fixed[N][N];
    int solution[N][N];
    int move_count;
    time_t start_time;
} Board;

typedef struct
{
    Board states[MAX_UNDO];
    int top;
} Stack;

/* ---------- Stack Operations ---------- */
void clear_stack(Stack *s) { s->top = -1; }

int peek(Stack *s, Board *out)
{
    if (s->top >= 0)
    {
        *out = s->states[s->top];
        return 1;
    }
    return 0;
}

void push(Stack *s, Board *b)
{
    if (s->top < MAX_UNDO - 1)
        s->states[++(s->top)] = *b;
    else
    {
        memmove(s->states, s->states + 1, sizeof(Board) * (MAX_UNDO - 1));
        s->states[MAX_UNDO - 1] = *b;
    }
}

int pop(Stack *s, Board *b)
{
    if (s->top >= 0)
    {
        *b = s->states[(s->top)--];
        return 1;
    }
    return 0;
}

/* ---------- Utility ---------- */
void copy_board(Board *dest, Board *src) { memcpy(dest, src, sizeof(Board)); }

int boards_equal(Board *a, Board *b)
{
    return memcmp(a->grid, b->grid, sizeof(a->grid)) == 0 &&
           memcmp(a->fixed, b->fixed, sizeof(a->fixed)) == 0 &&
           memcmp(a->pencil, b->pencil, sizeof(a->pencil)) == 0;
}

/* ---------- Sudoku Checks ---------- */
int in_row(int grid[N][N], int row, int num)
{
    for (int c = 0; c < N; c++)
        if (grid[row][c] == num)
            return 1;
    return 0;
}
int in_col(int grid[N][N], int col, int num)
{
    for (int r = 0; r < N; r++)
        if (grid[r][col] == num)
            return 1;
    return 0;
}
int in_box(int grid[N][N], int br, int bc, int num)
{
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            if (grid[br + r][bc + c] == num)
                return 1;
    return 0;
}
int is_valid_placement(int grid[N][N], int row, int col, int num)
{
    return !in_row(grid, row, num) &&
           !in_col(grid, col, num) &&
           !in_box(grid, row - row % 3, col - col % 3, num);
}

/* ---------- Printing ---------- */
void print_border()
{
    printf("+---------+---------+---------+\n");
}
void print_board(Board *b, int show_pencil)
{
    printf("\n");
    for (int r = 0; r < N; r++)
    {
        if (r % 3 == 0)
            print_border();
        for (int c = 0; c < N; c++)
        {
            if (c % 3 == 0)
                printf("| ");
            int v = b->grid[r][c];
            if (v)
                printf("%d ", v);
            else if (show_pencil && b->pencil[r][c])
                printf(". ");
            else
                printf(". ");
        }
        printf("|\n");
    }
    print_border();
    printf("Moves: %d | Elapsed: %lds\n", b->move_count, (long)(time(NULL) - b->start_time));
}

/* ---------- Solver Helpers ---------- */
int solve_count_rec(int grid[N][N], int *solutions_found, int limit)
{
    if (*solutions_found >= limit && limit > 0)
        return *solutions_found;
    int row = -1, col = -1;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            if (grid[r][c] == UNASSIGNED)
            {
                row = r;
                col = c;
                goto found;
            }
found:
    if (row == -1)
    {
        (*solutions_found)++;
        return *solutions_found;
    }
    for (int num = 1; num <= 9; num++)
    {
        if (is_valid_placement(grid, row, col, num))
        {
            grid[row][col] = num;
            solve_count_rec(grid, solutions_found, limit);
            if (*solutions_found >= limit && limit > 0)
            {
                grid[row][col] = UNASSIGNED;
                return *solutions_found;
            }
            grid[row][col] = UNASSIGNED;
        }
    }
    return *solutions_found;
}

/* ---------- Random Puzzle Generation ---------- */
int fill_grid_random(int grid[N][N])
{
    int row = -1, col = -1;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            if (grid[r][c] == UNASSIGNED)
            {
                row = r;
                col = c;
                goto found;
            }
found:
    if (row == -1)
        return 1;
    int nums[9];
    for (int i = 0; i < 9; i++)
        nums[i] = i + 1;
    for (int i = 8; i > 0; i--)
    {
        int j = rand() % (i + 1);
        int t = nums[i];
        nums[i] = nums[j];
        nums[j] = t;
    }
    for (int i = 0; i < 9; i++)
    {
        int num = nums[i];
        if (is_valid_placement(grid, row, col, num))
        {
            grid[row][col] = num;
            if (fill_grid_random(grid))
                return 1;
            grid[row][col] = UNASSIGNED;
        }
    }
    return 0;
}

void generate_puzzle(Board *b, int holes_target)
{
    int base[N][N] = {0}, solved_full[N][N];
    fill_grid_random(base);
    memcpy(solved_full, base, sizeof(base));

    int positions[81];
    for (int i = 0; i < 81; i++)
        positions[i] = i;
    for (int i = 80; i > 0; i--)
    {
        int j = rand() % (i + 1);
        int t = positions[i];
        positions[i] = positions[j];
        positions[j] = t;
    }

    int removed = 0;
    for (int idx = 0; idx < 81 && removed < holes_target; idx++)
    {
        int pos = positions[idx];
        int r = pos / 9, c = pos % 9;
        int backup = base[r][c];
        base[r][c] = UNASSIGNED;
        int copy[N][N];
        memcpy(copy, base, sizeof(base));
        int sols = 0;
        solve_count_rec(copy, &sols, 2);
        if (sols != 1)
            base[r][c] = backup;
        else
            removed++;
    }

    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
        {
            b->grid[r][c] = base[r][c];
            b->fixed[r][c] = (base[r][c] != UNASSIGNED);
            b->pencil[r][c] = 0x3FE;
            b->solution[r][c] = solved_full[r][c];
        }
    b->move_count = 0;
    b->start_time = time(NULL);
}

/* ---------- Game Functions ---------- */
int place_digit(Board *b, int r, int c, int d)
{
    if (r < 0 || r >= 9 || c < 0 || c >= 9 || d < 0 || d > 9)
        return 0;
    if (b->fixed[r][c])
        return 0;
    b->grid[r][c] = d;
    b->move_count++;
    return 1;
}

void toggle_pencil(Board *b, int r, int c, int d)
{
    if (!b->fixed[r][c] && d >= 1 && d <= 9)
        b->pencil[r][c] ^= (1 << d);
}

/* ---------- Menu ---------- */
void menu()
{
    printf("Sudoku - Commands:\n");
    printf(" p r c d  -> place digit (d=0 to clear)\n");
    printf(" t r c d  -> toggle pencil\n");
    printf(" h        -> hint\n");
    printf(" s        -> solve\n");
    printf(" u        -> undo\n");
    printf(" rdo      -> redo\n");
    printf(" save f   -> save game\n");
    printf(" load f   -> load game\n");
    printf(" show     -> show board\n");
    printf(" exit     -> quit\n");
}

/* ---------- Main ---------- */
int main()
{
    srand((unsigned int)time(NULL));
    Board board;
    Stack undo_stack, redo_stack;
    clear_stack(&undo_stack);
    clear_stack(&redo_stack);

    printf("Sudoku Game & Solver (fixed undo)\n");
    printf("Choose difficulty (1=Easy,2=Medium,3=Hard): ");
    int diff = 2;
    if (scanf("%d", &diff) != 1)
        diff = 2;
    int holes = (diff == 1 ? 36 : diff == 3 ? 54
                                            : 46);

    memset(&board, 0, sizeof(Board));
    generate_puzzle(&board, holes);

    int show_pencils = 0;
    int any_changes = 0;

    print_board(&board, show_pencils);
    menu();

    char cmd[32];
    while (1)
    {
        printf("\n> ");
        if (scanf("%s", cmd) != 1)
            break;

        if (strcmp(cmd, "p") == 0)
        {
            int r, c, d;
            scanf("%d %d %d", &r, &c, &d);
            r--;
            c--;
            Board snap;
            copy_board(&snap, &board);
            if (place_digit(&board, r, c, d))
            {
                push(&undo_stack, &snap);
                clear_stack(&redo_stack);
                any_changes = 1;
            }
            else
                printf("Invalid move.\n");
            print_board(&board, show_pencils);
        }

        else if (strcmp(cmd, "t") == 0)
        {
            int r, c, d;
            scanf("%d %d %d", &r, &c, &d);
            r--;
            c--;
            Board snap;
            copy_board(&snap, &board);
            toggle_pencil(&board, r, c, d);
            push(&undo_stack, &snap);
            clear_stack(&redo_stack);
            any_changes = 1;
            print_board(&board, show_pencils);
        }

        else if (strcmp(cmd, "u") == 0)
        {
            if (undo_stack.top < 0)
            {
                printf("Nothing to undo.\n");
            }
            else
            {
                Board prev;
                peek(&undo_stack, &prev);
                if (boards_equal(&prev, &board))
                {
                    printf("Nothing to undo.\n");
                }
                else
                {
                    Board popped;
                    if (pop(&undo_stack, &popped))
                    {
                        push(&redo_stack, &board);
                        copy_board(&board, &popped);
                        print_board(&board, show_pencils);
                        if (undo_stack.top < 0)
                            any_changes = 0;
                    }
                }
            }
        }

        else if (strcmp(cmd, "rdo") == 0)
        {
            Board next;
            if (pop(&redo_stack, &next))
            {
                push(&undo_stack, &board);
                copy_board(&board, &next);
                print_board(&board, show_pencils);
            }
            else
                printf("Nothing to redo.\n");
        }

        else if (strcmp(cmd, "show") == 0)
        {
            print_board(&board, show_pencils);
        }

        else if (strcmp(cmd, "exit") == 0)
        {
            printf("Bye!\n");
            break;
        }

        else
        {
            printf("Unknown command.\n");
        }
    }
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define N 9
#define UNASSIGNED 0
#define MAX_UNDO 200

typedef unsigned short us;

    typedef struct
    {
        int grid[N][N];
        us pencil[N][N];
        int fixed[N][N];
        int solution[N][N];
        int move_count;
        time_t start_time;
    } Board;

    typedef struct
    {
        Board states[MAX_UNDO];
        int top;
    } Stack;

    /* ---------- Stack Operations ---------- */
    void clear_stack(Stack * s) { s->top = -1; }

    int peek(Stack * s, Board * out)
    {
        if (s->top >= 0)
        {
            *out = s->states[s->top];
            return 1;
        }
        return 0;
    }

    void push(Stack * s, Board * b)
    {
        if (s->top < MAX_UNDO - 1)
            s->states[++(s->top)] = *b;
        else
        {
            memmove(s->states, s->states + 1, sizeof(Board) * (MAX_UNDO - 1));
            s->states[MAX_UNDO - 1] = *b;
        }
    }

    int pop(Stack * s, Board * b)
    {
        if (s->top >= 0)
        {
            *b = s->states[(s->top)--];
            return 1;
        }
        return 0;
    }

    /* ---------- Utility ---------- */
    void copy_board(Board * dest, Board * src) { memcpy(dest, src, sizeof(Board)); }

    int boards_equal(Board * a, Board * b)
    {
        return memcmp(a->grid, b->grid, sizeof(a->grid)) == 0 &&
               memcmp(a->fixed, b->fixed, sizeof(a->fixed)) == 0 &&
               memcmp(a->pencil, b->pencil, sizeof(a->pencil)) == 0;
    }

    /* ---------- Sudoku Checks ---------- */
    int in_row(int grid[N][N], int row, int num)
    {
        for (int c = 0; c < N; c++)
            if (grid[row][c] == num)
                return 1;
        return 0;
    }
    int in_col(int grid[N][N], int col, int num)
    {
        for (int r = 0; r < N; r++)
            if (grid[r][col] == num)
                return 1;
        return 0;
    }
    int in_box(int grid[N][N], int br, int bc, int num)
    {
        for (int r = 0; r < 3; r++)
            for (int c = 0; c < 3; c++)
                if (grid[br + r][bc + c] == num)
                    return 1;
        return 0;
    }
    int is_valid_placement(int grid[N][N], int row, int col, int num)
    {
        return !in_row(grid, row, num) &&
               !in_col(grid, col, num) &&
               !in_box(grid, row - row % 3, col - col % 3, num);
    }

    /* ---------- Printing ---------- */
    void print_border()
    {
        printf("+---------+---------+---------+\n");
    }
    void print_board(Board * b, int show_pencil)
    {
        printf("\n");
        for (int r = 0; r < N; r++)
        {
            if (r % 3 == 0)
                print_border();
            for (int c = 0; c < N; c++)
            {
                if (c % 3 == 0)
                    printf("| ");
                int v = b->grid[r][c];
                if (v)
                    printf("%d ", v);
                else if (show_pencil && b->pencil[r][c])
                    printf(". ");
                else
                    printf(". ");
            }
            printf("|\n");
        }
        print_border();
        printf("Moves: %d | Elapsed: %lds\n", b->move_count, (long)(time(NULL) - b->start_time));
    }

    /* ---------- Solver Helpers ---------- */
    int solve_count_rec(int grid[N][N], int *solutions_found, int limit)
    {
        if (*solutions_found >= limit && limit > 0)
            return *solutions_found;
        int row = -1, col = -1;
        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++)
                if (grid[r][c] == UNASSIGNED)
                {
                    row = r;
                    col = c;
                    goto found;
                }
    found:
        if (row == -1)
        {
            (*solutions_found)++;
            return *solutions_found;
        }
        for (int num = 1; num <= 9; num++)
        {
            if (is_valid_placement(grid, row, col, num))
            {
                grid[row][col] = num;
                solve_count_rec(grid, solutions_found, limit);
                if (*solutions_found >= limit && limit > 0)
                {
                    grid[row][col] = UNASSIGNED;
                    return *solutions_found;
                }
                grid[row][col] = UNASSIGNED;
            }
        }
        return *solutions_found;
    }

    /* ---------- Random Puzzle Generation ---------- */
    int fill_grid_random(int grid[N][N])
    {
        int row = -1, col = -1;
        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++)
                if (grid[r][c] == UNASSIGNED)
                {
                    row = r;
                    col = c;
                    goto found;
                }
    found:
        if (row == -1)
            return 1;
        int nums[9];
        for (int i = 0; i < 9; i++)
            nums[i] = i + 1;
        for (int i = 8; i > 0; i--)
        {
            int j = rand() % (i + 1);
            int t = nums[i];
            nums[i] = nums[j];
            nums[j] = t;
        }
        for (int i = 0; i < 9; i++)
        {
            int num = nums[i];
            if (is_valid_placement(grid, row, col, num))
            {
                grid[row][col] = num;
                if (fill_grid_random(grid))
                    return 1;
                grid[row][col] = UNASSIGNED;
            }
        }
        return 0;
    }

    void generate_puzzle(Board * b, int holes_target)
    {
        int base[N][N] = {0}, solved_full[N][N];
        fill_grid_random(base);
        memcpy(solved_full, base, sizeof(base));

        int positions[81];
        for (int i = 0; i < 81; i++)
            positions[i] = i;
        for (int i = 80; i > 0; i--)
        {
            int j = rand() % (i + 1);
            int t = positions[i];
            positions[i] = positions[j];
            positions[j] = t;
        }

        int removed = 0;
        for (int idx = 0; idx < 81 && removed < holes_target; idx++)
        {
            int pos = positions[idx];
            int r = pos / 9, c = pos % 9;
            int backup = base[r][c];
            base[r][c] = UNASSIGNED;
            int copy[N][N];
            memcpy(copy, base, sizeof(base));
            int sols = 0;
            solve_count_rec(copy, &sols, 2);
            if (sols != 1)
                base[r][c] = backup;
            else
                removed++;
        }

        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++)
            {
                b->grid[r][c] = base[r][c];
                b->fixed[r][c] = (base[r][c] != UNASSIGNED);
                b->pencil[r][c] = 0x3FE;
                b->solution[r][c] = solved_full[r][c];
            }
        b->move_count = 0;
        b->start_time = time(NULL);
    }

    /* ---------- Game Functions ---------- */
    int place_digit(Board * b, int r, int c, int d)
    {
        if (r < 0 || r >= 9 || c < 0 || c >= 9 || d < 0 || d > 9)
            return 0;
        if (b->fixed[r][c])
            return 0;
        b->grid[r][c] = d;
        b->move_count++;
        return 1;
    }

    void toggle_pencil(Board * b, int r, int c, int d)
    {
        if (!b->fixed[r][c] && d >= 1 && d <= 9)
            b->pencil[r][c] ^= (1 << d);
    }

    /* ---------- Menu ---------- */
    void menu()
    {
        printf("Sudoku - Commands:\n");
        printf(" p r c d  -> place digit (d=0 to clear)\n");
        printf(" t r c d  -> toggle pencil\n");
        printf(" h        -> hint\n");
        printf(" s        -> solve\n");
        printf(" u        -> undo\n");
        printf(" rdo      -> redo\n");
        printf(" save f   -> save game\n");
        printf(" load f   -> load game\n");
        printf(" show     -> show board\n");
        printf(" exit     -> quit\n");
    }

    /* ---------- Main ---------- */
    int main()
    {
        srand((unsigned int)time(NULL));
        Board board;
        Stack undo_stack, redo_stack;
        clear_stack(&undo_stack);
        clear_stack(&redo_stack);

        printf("Sudoku Game & Solver (fixed undo)\n");
        printf("Choose difficulty (1=Easy,2=Medium,3=Hard): ");
        int diff = 2;
        if (scanf("%d", &diff) != 1)
            diff = 2;
        int holes = (diff == 1 ? 36 : diff == 3 ? 54
                                                : 46);

        memset(&board, 0, sizeof(Board));
        generate_puzzle(&board, holes);

        int show_pencils = 0;
        int any_changes = 0;

        print_board(&board, show_pencils);
        menu();

        char cmd[32];
        while (1)
        {
            printf("\n> ");
            if (scanf("%s", cmd) != 1)
                break;

            if (strcmp(cmd, "p") == 0)
            {
                int r, c, d;
                scanf("%d %d %d", &r, &c, &d);
                r--;
                c--;
                Board snap;
                copy_board(&snap, &board);
                if (place_digit(&board, r, c, d))
                {
                    push(&undo_stack, &snap);
                    clear_stack(&redo_stack);
                    any_changes = 1;
                }
                else
                    printf("Invalid move.\n");
                print_board(&board, show_pencils);
            }

            else if (strcmp(cmd, "t") == 0)
            {
                int r, c, d;
                scanf("%d %d %d", &r, &c, &d);
                r--;
                c--;
                Board snap;
                copy_board(&snap, &board);
                toggle_pencil(&board, r, c, d);
                push(&undo_stack, &snap);
                clear_stack(&redo_stack);
                any_changes = 1;
                print_board(&board, show_pencils);
            }

            else if (strcmp(cmd, "u") == 0)
            {
                if (undo_stack.top < 0)
                {
                    printf("Nothing to undo.\n");
                }
                else
                {
                    Board prev;
                    peek(&undo_stack, &prev);
                    if (boards_equal(&prev, &board))
                    {
                        printf("Nothing to undo.\n");
                    }
                    else
                    {
                        Board popped;
                        if (pop(&undo_stack, &popped))
                        {
                            push(&redo_stack, &board);
                            copy_board(&board, &popped);
                            print_board(&board, show_pencils);
                            if (undo_stack.top < 0)
                                any_changes = 0;
                        }
                    }
                }
            }

            else if (strcmp(cmd, "rdo") == 0)
            {
                Board next;
                if (pop(&redo_stack, &next))
                {
                    push(&undo_stack, &board);
                    copy_board(&board, &next);
                    print_board(&board, show_pencils);
                }
                else
                    printf("Nothing to redo.\n");
            }

            else if (strcmp(cmd, "show") == 0)
            {
                print_board(&board, show_pencils);
            }

            else if (strcmp(cmd, "exit") == 0)
            {
                printf("Bye!\n");
                break;
            }

            else
            {
                printf("Unknown command.\n");
            }
        }
        return 0;
    }

    return 0;
}