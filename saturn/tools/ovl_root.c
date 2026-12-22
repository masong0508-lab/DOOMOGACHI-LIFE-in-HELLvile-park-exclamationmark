/* saturn/tools/ovl_root.c - for the overlay report only (saturn/Makefile `ovl-report`): what saturn/src's jo_main
 * calls in the core, as one main() that ovl_plan.py can start its walk from. Never linked into the game. */
void doomo_init(void);
void doomo_frame(void);

int main(void)
{
    doomo_init();
    for (;;) doomo_frame();
}
