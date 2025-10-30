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
    int grid[N][N];     // current board (0 = empty)
    us pencil[N][N];    // bitmask candidates bits 1..9 => bit 1<<digit
    int fixed[N][N];    // 1 if original cell (not editable)
    int solution[N][N]; // full solved grid to validate at end
    int move_count;
    time_t start_time;
} Board;

typedef struct
{
    Board states[MAX_UNDO];
    int top;
} Stack;

void push(Stack *s, Board *b)
{
    if (s->top < MAX_UNDO - 1)
    {
        s->states[++(s->top)] = *b;
    }
    else
    {
        // rotate left (drop oldest) then push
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

void clear_stack(Stack *s) { s->top = -1; }

/* Utility */
void copy_board(Board *dest, Board *src) { memcpy(dest, src, sizeof(Board)); }

/* Added from 1.c: stack peek and board equality helpers */
int peek(Stack *s, Board *out)
{
    if (s->top >= 0)
    {
        *out = s->states[s->top];
        return 1;
    }
    return 0;
}

int boards_equal(Board *a, Board *b)
{
    return memcmp(a->grid, b->grid, sizeof(a->grid)) == 0 &&
           memcmp(a->fixed, b->fixed, sizeof(a->fixed)) == 0 &&
           memcmp(a->pencil, b->pencil, sizeof(a->pencil)) == 0;
}

void print_border()
{
    printf("+---------+---------+---------+\n");
}

void print_board(Board *b, int show_pencil)
{
    int r, c, k;
    printf("\n");
    for (r = 0; r < N; r++)
    {
        if (r % 3 == 0)
            print_border();
        for (c = 0; c < N; c++)
        {
            if (c % 3 == 0)
                printf("| ");
            int v = b->grid[r][c];
            if (v != 0)
                printf("%d ", v);
            else if (show_pencil && b->pencil[r][c])
            {
                // show a compressed candidate count (1-9 -> digit if single candidate)
                us mask = b->pencil[r][c];
                if (mask && (mask & (mask - 1)) == 0)
                {
                    int d = __builtin_ctz(mask) + 1;
                    printf("%d ", d);
                }
                else
                {
                    printf(". ");
                }
            }
            else
                printf(". ");
        }
        printf("|\n");
    }
    print_border();
    printf("Moves: %d | Elapsed: %lds\n", b->move_count, (long)(time(NULL) - b->start_time));
}

/* Sudoku helper checks */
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
int in_box(int grid[N][N], int boxStartRow, int boxStartCol, int num)
{
    for (int r = 0; r < 3; r++)
        for (int c = 0; c < 3; c++)
            if (grid[boxStartRow + r][boxStartCol + c] == num)
                return 1;
    return 0;
}

int is_valid_placement(int grid[N][N], int row, int col, int num)
{
    return !in_row(grid, row, num) && !in_col(grid, col, num) && !in_box(grid, row - row % 3, col - col % 3, num);
}

/* Backtracking solver; if limit>0 stops after finding 'limit' solutions and returns count */
int solve_count_rec(int grid[N][N], int *solutions_found, int limit)
{
    if (*solutions_found >= limit && limit > 0)
        return *solutions_found;
    int row = -1, col = -1;
    for (int r = 0; r < N; r++)
    {
        for (int c = 0; c < N; c++)
        {
            if (grid[r][c] == UNASSIGNED)
            {
                row = r;
                col = c;
                goto found;
            }
        }
    }
found:
    if (row == -1)
    {
        (*solutions_found)++;
        return *solutions_found;
    }
    // choose candidate ordering 1..9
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

int solve_board(int grid[N][N])
{
    int solutions = 0;
    solve_count_rec(grid, &solutions, 1);
    return solutions == 1; // solvable (has at least one solution)
}

/* Generate a fully solved board via randomized backtracking */
int fill_grid_random(int grid[N][N])
{
    int row = -1, col = -1;
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            if (grid[r][c] == UNASSIGNED)
            {
                row = r;
                col = c;
                goto ffound;
            }
ffound:
    if (row == -1)
        return 1;
    int nums[9];
    for (int i = 0; i < 9; i++)
        nums[i] = i + 1;
    // shuffle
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

/* Create puzzle from full solution: remove cells while preserving uniqueness upto 2-sol limit */
void generate_puzzle(Board *b, int holes_target)
{
    int base[N][N];
    int solved_full[N][N];
    // start with empty and fill randomly
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            base[r][c] = UNASSIGNED;
    fill_grid_random(base);
    // keep a copy of the full solution before removing cells
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            solved_full[r][c] = base[r][c];
    int cellsToRemove = holes_target;
    // list of all positions shuffled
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
    for (int idx = 0; idx < 81 && removed < cellsToRemove; idx++)
    {
        int pos = positions[idx];
        int r = pos / 9, c = pos % 9;
        int backup = base[r][c];
        base[r][c] = UNASSIGNED;
        // copy and count solutions up to 2
        int copy[N][N];
        for (int rr = 0; rr < N; rr++)
            for (int cc = 0; cc < N; cc++)
                copy[rr][cc] = base[rr][cc];
        int sols = 0;
        solve_count_rec(copy, &sols, 2);
        if (sols != 1)
        {
            // can't remove, restore
            base[r][c] = backup;
        }
        else
        {
            removed++;
        }
    }
    // Put into board structure
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
        {
            b->grid[r][c] = base[r][c];
            b->fixed[r][c] = (base[r][c] != UNASSIGNED);
            b->pencil[r][c] = 0x3FE; // bits 1..9 set by default (0x3FE = bits 1..9)
            b->solution[r][c] = solved_full[r][c];
        }
    b->move_count = 0;
    b->start_time = time(NULL);
}

/* Utility: load solution grid from file (simple format) - used for save/load */
int save_game(Board *b, const char *fname)
{
    FILE *f = fopen(fname, "wb");
    if (!f)
        return 0;
    fwrite(b, sizeof(Board), 1, f);
    fclose(f);
    return 1;
}
int load_game(Board *b, const char *fname)
{
    FILE *f = fopen(fname, "rb");
    if (!f)
        return 0;
    if (fread(b, sizeof(Board), 1, f) != 1)
    {
        fclose(f);
        return 0;
    }
    fclose(f);
    return 1;
}

/* Game actions */
int place_digit(Board *b, int r, int c, int d)
{
    if (r < 0 || r >= 9 || c < 0 || c >= 9 || d < 0 || d > 9)
        return 0;
    if (b->fixed[r][c])
        return 0;
    if (d == 0)
    {
        b->grid[r][c] = 0; // clear
    }
    else
    {
        // Allow any input 1..9; do not block on Sudoku rule conflicts
        b->grid[r][c] = d;
    }
    // update pencils in related cells (basic elimination)
    for (int i = 0; i < 9; i++)
    {
        if (b->grid[r][i] == 0)
            b->pencil[r][i] &= ~(1 << d);
        if (b->grid[i][c] == 0)
            b->pencil[i][c] &= ~(1 << d);
    }
    int br = r - r % 3, bc = c - c % 3;
    for (int rr = 0; rr < 3; rr++)
        for (int cc = 0; cc < 3; cc++)
        {
            int rr2 = br + rr, cc2 = bc + cc;
            if (b->grid[rr2][cc2] == 0)
                b->pencil[rr2][cc2] &= ~(1 << d);
        }
    b->move_count++;
    return 1;
}

/* Reveal a hint: put correct digit from solution (we need full solution) */
/* We will compute one solution of current puzzle + fixed cells using solver, and reveal one cell. */
int reveal_hint(Board *b)
{
    int grid_copy[N][N];
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            grid_copy[r][c] = b->grid[r][c];
    // Try to solve (one solution) by backtracking but returning the solved grid
    // We'll implement simple solver that fills the board (non-uniqueness may cause arbitrary solution).
    // Use recursive solver that fills grid_copy
    int found = 0;
    // Reuse solve_count_rec style but fill final solution when finished
    // We'll create a solver that writes into result grid when solved
    int solved_grid[N][N];
function:;
    // We'll implement an inner recursive function via a static nested function emulation using global variables is messy;
    // Instead implement a simple recursion with function pointer-like approach:
    // Use a stackless backtracking iterative? Simpler: call recursive function declared below.
    // For simplicity, implement a local recursive function via a helper declared above (ok to declare static helper).

    // We'll call a helper below:
    int solved = 0;
    // helper declaration
    int helper(int g[N][N], int out[N][N])
    {
        int row = -1, col = -1;
        for (int r = 0; r < N; r++)
            for (int c = 0; c < N; c++)
                if (g[r][c] == UNASSIGNED)
                {
                    row = r;
                    col = c;
                    goto hao;
                }
    hao:
        if (row == -1)
        {
            for (int rr = 0; rr < N; rr++)
                for (int cc = 0; cc < N; cc++)
                    out[rr][cc] = g[rr][cc];
            return 1;
        }
        for (int num = 1; num <= 9; num++)
        {
            if (is_valid_placement(g, row, col, num))
            {
                g[row][col] = num;
                if (helper(g, out))
                    return 1;
                g[row][col] = UNASSIGNED;
            }
        }
        return 0;
    }
    if (helper(grid_copy, solved_grid))
    {
        // find an empty cell in b and fill according to solved_grid
        for (int r = 0; r < N; r++)
        {
            for (int c = 0; c < N; c++)
            {
                if (b->grid[r][c] == UNASSIGNED && !b->fixed[r][c])
                {
                    b->grid[r][c] = solved_grid[r][c];
                    b->move_count++;
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* Helper to toggle pencil marks for a cell: set or clear a candidate */
void toggle_pencil(Board *b, int r, int c, int d)
{
    if (b->fixed[r][c])
        return;
    if (d < 1 || d > 9)
        return;
    b->pencil[r][c] ^= (1 << d);
}

/* Check if board is completely filled and valid */
int is_complete_and_valid(Board *b)
{
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
        {
            int v = b->grid[r][c];
            if (v == 0)
                return 0;
            if (!is_valid_placement(b->grid, r, c, v))
            {
                // Note: this naive check fails because is_valid_placement checks if v exists in row/col/box
                // including the same cell. So we temporarily clear then check.
                int tmp = b->grid[r][c];
                b->grid[r][c] = UNASSIGNED;
                int ok = is_valid_placement(b->grid, r, c, tmp);
                b->grid[r][c] = tmp;
                if (!ok)
                    return 0;
            }
        }
    return 1;
}

/* CLI menus and loop */
void menu()
{
    printf("Sudoku - C version\n");
    printf("Commands:\n");
    printf("  p r c d  -> place digit d at row r col c (1-based). d=0 to clear\n");
    printf("  t r c d  -> toggle pencil mark digit d at r c\n");
    printf("  h        -> hint (reveal one correct cell)\n");
    printf("  s        -> solve (show solution)\n");
    printf("  pstate        -> solve (show solution)\n");
    printf("  u        -> undo\n");
    printf("  rdo      -> redo\n");
    printf("  save fname -> save game\n");
    printf("  load fname -> load game\n");
    printf("  show     -> print board\n");
    printf("  exit     -> quit\n");
}
/* existing functions above... */

/* --- ANSI color codes for terminal --- */
#define COLOR_RESET "\x1b[0m"
#define COLOR_RED "\x1b[31;40m"     // red text, black background
#define COLOR_GREEN "\x1b[32;40m"   // green text, black background
#define COLOR_DEFAULT "\x1b[37;40m" // white text, black background

/* Print final board with color-coded result */
void print_colored_result(Board *b)
{
    printf("\n");
    for (int r = 0; r < N; r++)
    {
        if (r % 3 == 0)
            printf("+---------+---------+---------+\n");
        for (int c = 0; c < N; c++)
        {
            if (c % 3 == 0)
                printf("| ");
            int v = b->grid[r][c];
            if (b->fixed[r][c])
            {
                printf(COLOR_DEFAULT "%d " COLOR_RESET, v);
            }
            else if (v == b->solution[r][c])
            {
                printf(COLOR_GREEN "%d " COLOR_RESET, v);
            }
            else
            {
                printf(COLOR_RED "%d " COLOR_RESET, v);
            }
        }
        printf("|\n");
    }
    printf("+---------+---------+---------+\n");
}

/* Top-level interactive play */
int main()
{
    srand((unsigned int)time(NULL));
    Board board;
    Board solved_copy;
    Stack undo_stack, redo_stack;
    clear_stack(&undo_stack);
    clear_stack(&redo_stack);

    printf("Sudoku Game & Solver in C\n");
    printf("Choose difficulty (1=Easy,2=Medium,3=Hard): ");
    int diff = 2;
    if (scanf("%d", &diff) != 1)
        diff = 2;
    int holes;
    if (diff == 1)
        holes = 36; // easy: remove 36 cells (~45 filled)
    else if (diff == 3)
        holes = 54; // hard: remove more
    else
        holes = 46; // medium
    // generate puzzle
    memset(&board, 0, sizeof(Board));
    generate_puzzle(&board, holes);
    // reset pencil marks to all candidates for empties
    for (int r = 0; r < N; r++)
        for (int c = 0; c < N; c++)
            if (board.grid[r][c] == 0)
                board.pencil[r][c] = 0x3FE;
            else
                board.pencil[r][c] = 0;
    board.move_count = 0;
    board.start_time = time(NULL);

    // Do not push initial state; no undo until first change

    char cmd[64];
    int show_pencils = 0;
    int any_changes = 0;
    int used_solver = 0;
    print_board(&board, show_pencils);

    menu();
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
            Board snapshot;
            copy_board(&snapshot, &board);
            if (!place_digit(&board, r, c, d))
            {
                printf("Invalid input (out of range or fixed cell).\n");
            }
            else
            {
                push(&undo_stack, &snapshot);
                clear_stack(&redo_stack);
                any_changes = 1;
            }
            print_board(&board, show_pencils);
        }
        else if (strcmp(cmd, "t") == 0)
        {
            int r, c, d;
            scanf("%d %d %d", &r, &c, &d);
            r--;
            c--;
            Board snapshot;
            copy_board(&snapshot, &board);
            toggle_pencil(&board, r, c, d);
            push(&undo_stack, &snapshot);
            clear_stack(&redo_stack);
            any_changes = 1;
            print_board(&board, show_pencils);
        }
        else if (strcmp(cmd, "h") == 0)
        {
            Board snapshot;
            copy_board(&snapshot, &board);
            if (reveal_hint(&board))
            {
                push(&undo_stack, &snapshot);
                clear_stack(&redo_stack);
                any_changes = 1;
                printf("Hint revealed.\n");
            }
            else
                printf("No hint available.\n");
            print_board(&board, show_pencils);
        }
        else if (strcmp(cmd, "s") == 0)
        {
            int grid_copy[N][N];
            for (int r = 0; r < N; r++)
                for (int c = 0; c < N; c++)
                    grid_copy[r][c] = board.grid[r][c];
            int sols = 0;
            solve_count_rec(grid_copy, &sols, 1);
            if (sols == 0)
            {
                printf("No solution exists for current grid (maybe conflicting entries).\n");
            }
            else
            {
                // Fill board with solution using helper from reveal_hint: reuse same helper approach
                // We'll re-solve and produce solved grid:
                int solved_grid[N][N];
                // simple recursive solver
                int helper2(int g[N][N], int out[N][N])
                {
                    int row = -1, col = -1;
                    for (int rr = 0; rr < N; rr++)
                        for (int cc = 0; cc < N; cc++)
                            if (g[rr][cc] == UNASSIGNED)
                            {
                                row = rr;
                                col = cc;
                                goto lab;
                            }
                lab:
                    if (row == -1)
                    {
                        for (int rr = 0; rr < N; rr++)
                            for (int cc = 0; cc < N; cc++)
                                out[rr][cc] = g[rr][cc];
                        return 1;
                    }
                    for (int num = 1; num <= 9; num++)
                    {
                        if (is_valid_placement(g, row, col, num))
                        {
                            g[row][col] = num;
                            if (helper2(g, out))
                                return 1;
                            g[row][col] = UNASSIGNED;
                        }
                    }
                    return 0;
                }
                int tmpgrid[N][N];
                for (int rr = 0; rr < N; rr++)
                    for (int cc = 0; cc < N; cc++)
                        tmpgrid[rr][cc] = board.grid[rr][cc];
                if (helper2(tmpgrid, solved_grid))
                {
                    Board snapshot;
                    copy_board(&snapshot, &board);
                    for (int rr = 0; rr < N; rr++)
                        for (int cc = 0; cc < N; cc++)
                            board.grid[rr][cc] = solved_grid[rr][cc];
                    // also refresh stored solution (optional)
                    for (int rr = 0; rr < N; rr++)
                        for (int cc = 0; cc < N; cc++)
                            board.solution[rr][cc] = solved_grid[rr][cc];
                    push(&undo_stack, &snapshot);
                    clear_stack(&redo_stack);
                    used_solver = 1;
                    any_changes = 1;
                    print_board(&board, show_pencils);
                    printf("Better luck next time.\n");
                    break;
                }
                else
                    printf("Unexpected: couldn't build solution grid.\n");
            }
        }
        else if (strcmp(cmd, "u") == 0)
        {
            if (undo_stack.top < 0)
            {
                printf("Nothing to undo.\n");
            }
            else
            {
                Board prevTop;
                if (peek(&undo_stack, &prevTop) && boards_equal(&prevTop, &board))
                {
                    printf("Nothing to undo.\n");
                }
                else
                {
                    Board prev;
                    if (pop(&undo_stack, &prev))
                    {
                        // current into redo
                        push(&redo_stack, &board);
                        copy_board(&board, &prev);
                        print_board(&board, show_pencils);
                        if (undo_stack.top < 0)
                            any_changes = 0;
                    }
                    else
                    {
                        printf("Nothing to undo.\n");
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
        else if (strcmp(cmd, "save") == 0)
        {
            char fname[128];
            scanf("%s", fname);
            if (save_game(&board, fname))
                printf("Saved to %s\n", fname);
            else
                printf("Save failed.\n");
        }
        else if (strcmp(cmd, "load") == 0)
        {
            char fname[128];
            scanf("%s", fname);
            Board loaded;
            if (load_game(&loaded, fname))
            {
                copy_board(&board, &loaded);
                clear_stack(&undo_stack);
                clear_stack(&redo_stack);
                any_changes = 0;
                used_solver = 0;
                printf("Loaded from %s\n", fname);
                print_board(&board, show_pencils);
            }
            else
                printf("Load failed.\n");
        }
        else if (strcmp(cmd, "show") == 0)
        {
            print_board(&board, show_pencils);
        }
        else if (strcmp(cmd, "pstate") == 0)
        {
            int r, c;
            scanf("%d %d", &r, &c);
            r--; // convert from 1-based to 0-based
            c--;
            if (r < 0 || r >= 9 || c < 0 || c >= 9)
            {
                printf("Invalid cell coordinates.\n");
                continue;
            }

            printf("Pencil marks at cell (%d,%d): ", r + 1, c + 1);
            us mask = board.pencil[r][c];
            int any = 0;
            for (int d = 1; d <= 9; d++)
            {
                if (mask & (1 << d))
                {
                    printf("%d ", d);
                    any = 1;
                }
            }
            if (!any)
                printf("(none)");
            printf("\n");
        }

        else if (strcmp(cmd, "pencils") == 0)
        {
            show_pencils = !show_pencils;
            printf("Pencil marks %s\n", show_pencils ? "ON" : "OFF");
            print_board(&board, show_pencils);
        }
        else if (strcmp(cmd, "exit") == 0)
        {
            printf("Bye!\n");
            break;
        }
        else
        {
            printf("Unknown command. Available: p,t,h,s,u,rdo,save,load,show,pencils,exit\n");
            // flush rest of line to avoid infinite loop
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF)
                ;
        }

        // End condition: when board is fully filled, report wrong inputs count vs solution
        int all_filled = 1;
        for (int rr = 0; rr < N; rr++)
            for (int cc = 0; cc < N; cc++)
                if (board.grid[rr][cc] == 0)
                    all_filled = 0;
        if (all_filled)
        {
            int wrong = 0;
            for (int rr = 0; rr < N; rr++)
                for (int cc = 0; cc < N; cc++)
                    if (board.grid[rr][cc] != board.solution[rr][cc])
                        wrong++;
            print_colored_result(&board);
            if (wrong == 0)
                printf("Congratulations! Puzzle solved in %d moves and %lds.\n", board.move_count, (long)(time(NULL) - board.start_time));
            else
                printf("Finished entries. Wrong inputs: %d.\n", wrong);
            break;
        }
    }
    return 0;
}