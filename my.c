#include <stdio.h>
#include <string.h>
#include <time.h>
#define N 9
typedef unsigned short us;
typedef struct
{
    int grid[N][N];
    us pencil[N][N];
    int fixed[N][N];
    int solution[N][N];
    int move_count;
    time_t start_time;
    /* data */
} Board;
typedef struct
{
    Board states[200];
    int top;
    /* data */
} Stack;
void push(Stack *s, Board *b)
{
    if (s->top < 199)
    {
        s->states[++(s->top)] = *b;
        /* code */
    }
    else
    {
        memmove(s->states, s->states + 1, sizeof(Board) * (199));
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
void clear_stack(Stack *s)
{
    s->top = -1;
}
int peek(Stack *s, Board *b)
{
    if (s->top >= 0)
    {
        *b = s->states[s->top];
        return 1;
        /* code */
    }
    return 0;
}
void print_border()
{
    printf("+---------+---------+---------+\n");
}
void print_board(Board *b,int show_pencil)
{
    int r, c, k;
    for (r = 0; r < 9; r++)
    {
        if (r % 3 == 0)
        {
            print_border();
            /* code */
        }
        for (c = 0; c < 9; c++)
        {
            if (c % 3 == 0)
            {
                printf("| ");
                /* code */
            }
            int x = b->grid[r][c];
            if (x!=0)
            {
                printf("%d ",x);
                /* code */
            }
            else if (show_pencil && b->grid[r][c])
            {
                us mask = b->grid[r][c];
                if (mask&&(mask&(mask-1))==0)
                {
                    int d=__builtin_ctz(mask)+1;//for counting trailing zero
                    printf("%d ",d);
                }
                else
                {
                    printf(". ");
                }
            }
            
            else printf(". ");
            /* code */
        }
        printf("|\n");
        /* code */
    }
    print_border();
}
int main()
{
    return 0;
}