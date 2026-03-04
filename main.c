#include<ncurses.h>
#include<unistd.h>

#define DELAY 16000 // avg 60FPS
#define MAX_BULLETS 50

#define ENEMY_ROWS 4
#define ENEMY_COLS 8
#define MAX_ENEMIES (ENEMY_ROWS * ENEMY_COLS)

typedef struct 
{
    int x;
    int y;
    int alive;
}Enemy;


typedef struct 
{
    int x;
    int y;
    int active;
}Bullet;


typedef struct 
{
    int x;
    int y;
} Player;

void init_ncurses()
{
    initscr();
    noecho();
    curs_set(FALSE);
    keypad(stdscr,TRUE);
    nodelay(stdscr, TRUE);
}

void cleanup()
{
    endwin();
}

void init_enemies(Enemy enemies[])
{
    int index = 0;
    int start_y = 1;
    int start_x = 10;

    for (int row = 0; row < ENEMY_ROWS; row++)
    {
        for (int col = 0; col < ENEMY_COLS; col++)
        {
            enemies[index].x = start_x + col * 4;
            enemies[index].y = start_y + row * 2;
            enemies[index].alive = 1;
            index++;
        }
        
    }
    
}


void update_enemies(Enemy enemies[], int max_x, int *direction)
{
    int change_direction = 0;

    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if(enemies[i].alive)
        {
            if ((enemies[i].x >= max_x - 2 && *direction == 1) ||(enemies[i].x <= 1 && *direction == -1) )
            {
                change_direction = 1;
            }
            
        }
    }
    if (change_direction)
    {
        *direction *= -1;


        // Move all enemies down slightly
        for (int i = 0; i < MAX_ENEMIES; i++)
        {
            if(enemies[i].alive)
            {
                enemies[i].y++;
            }
        }
    }else{
            for (int i = 0; i < MAX_ENEMIES; i++)
            {
                if (enemies[i].alive)
                {
                    enemies[i].x += *direction;
                }
                
            }
            
        }
    
    
}


void shoot(Player *p, Bullet bullets[])
{
    for(int i=0; i<MAX_BULLETS;i++)
    {
        if(!bullets[i].active){
            bullets[i].active = 1;
            bullets[i].x = p->x;
            bullets[i].y = p->y;
            break;
        }
    }
}

void update_bullets(Bullet bullets[])
{
    for(int i=0; i<MAX_BULLETS;i++)
    {
        if(bullets[i].active){
            bullets[i].y--;

            if(bullets[i].y < 0)
            {
                bullets[i].active = 0;
            }
        }
    }
}


void handle_input(Player *p, Bullet bullets[], int max_x)
{
    int ch = getch();

    switch (ch)
    {
    case KEY_LEFT:
        if (p->x > 1)
        {
            p->x--;
        }
        break;
    case KEY_RIGHT:
        if (p->x < max_x - 2)
        {
            p->x++;
        }
        break;   
    case ' ':
        shoot(p, bullets);
        break;   
    case 'q':
        cleanup();
        _exit(0);
    }
}





void check_collisions(Bullet bullets[], Enemy enemies[], int *score)
{
    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if (!bullets[i].active)
        {
            continue;
        }
        for (int j = 0; j < MAX_ENEMIES; j++)
        {
            if (!enemies[j].alive)
            {
                continue;
            }
            if (bullets[i].x == enemies[j].x && bullets[i].y == enemies[j].y )
            {
                bullets[i].active = 0;
                enemies[j].alive = 0;
                (*score) += 10;
                break;
            }
            
            
        }
        
        
    }
    
}

//Winning
int all_enemies_dead(Enemy enemies[])
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if(enemies[i].alive)
        {return 0;}
    }
    return -1;
    
}

//Game Over
int enemy_reached_player(Enemy enemies[],Player *p)
{
    for (int i = 0; i < MAX_ENEMIES; i++)
    {
        if(enemies[i].alive && enemies[i].y >= p->y )
        {return 1;}

    }
    return 0;
}

void render(Player *p, Bullet bullets[], Enemy enemies[], int score)
{
    clear();
    mvprintw(p->y, p->x, "^");
    mvprintw(0, 2, "SCORE: %d",score);

    for (int i = 0; i < MAX_BULLETS; i++)
    {
        if(bullets[i].active)
        {
            mvprintw(bullets[i].y,bullets[i].x, "|");
        }
    }
    for (int i = 0; i < MAX_ENEMIES; i++)
        {
            if (enemies[i].alive)
            {  
                mvprintw(enemies[i].y, enemies[i].x, "W");

            }
        }
    
    refresh();
}

int main(){
    init_ncurses();

    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);

    int enemy_timer = 0;
    int enemy_speed = 8;

    int bullet_timer = 0;
    int bullet_speed = 3; //higher = slower;

    int score = 0;


    //Game State 
    int running = 1;
    int game_over = 0;
    int win = 0;

    Player player = {max_x / 2, max_y - 3};
    Bullet bullets[MAX_BULLETS] = {0};

    Enemy enemies[MAX_ENEMIES];
    init_enemies(enemies);
    int enemy_direction = 1;  // 1 = right, -1 = left

    while (running)
    {
        handle_input(&player,bullets,max_x);

        bullet_timer++;
        if(bullet_timer >= bullet_speed)
        {
            update_bullets(bullets);
            bullet_timer = 0;
        }
            check_collisions(bullets, enemies, &score);
            if (all_enemies_dead(enemies)) {
                win = 1;
                running = 0;
            }

            if (enemy_reached_player(enemies, &player)) {
                game_over = 1;
                running = 0;
            }

        enemy_timer++;
        if(enemy_timer >= enemy_speed){
            update_enemies(enemies,max_x, &enemy_direction);
            enemy_timer = 0;
        }
        render(&player, bullets, enemies,score);
        usleep(DELAY);
    }

    clear();

    if (win)
        mvprintw(max_y / 2, max_x / 2 - 5, "YOU WIN!");
    else if (game_over)
        mvprintw(max_y / 2, max_x / 2 - 5, "GAME OVER");

    mvprintw(max_y / 2 + 1, max_x / 2 - 10, "Final Score: %d", score);
    mvprintw(max_y / 2 + 3, max_x / 2 - 15, "Press any key to exit");

    nodelay(stdscr, FALSE);
    getch();

    cleanup();
    return 0;
    
}