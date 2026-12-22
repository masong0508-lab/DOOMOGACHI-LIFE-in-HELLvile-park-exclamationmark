/* saturn/tools/ovl_root.c - for the overlay plan only (saturn/Makefile `ovl-report`): Jo Engine's main() calls the
 * game's jo_main() (saturn/src/main.c), which the planner also reads (an analysis copy of saturn/src), so its walk
 * starts where the console's does. Never linked into the game. */
void jo_main(void);

int main(void)
{
    jo_main();
    return 0;
}
