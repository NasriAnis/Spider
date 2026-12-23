#include <arch.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <io.h>
#include <kernel/console.h>
#include <kernel/kstate.h>

KernelState kstate = {0};

// clang-format off
static const char spider_logo[] =
	"              ___s*=?9RBqy__\n"
	"          ,/=\"^`         `\"\"9Bqyy_  _jxPRg_\n"
	"                               `\"9Qg\"`   \"9Q_\n"
	"                                -*Q@g_    3c9g_\n"
	"                                   \"QQ_     j@'\n"
	"                                     R@_    j@g    jygBQ_\n"
	"          ________                    9@_  _@@F  _gF^___jyg@BBBQgyyyy___\n"
	"__,x*=?\"\"\"\"\"\"\"\"\"99RRBmgyyj___          3@g j@@' j@$y@QQ@@$$ypmpyy__\"\"9RBg_\n"
	"                       `\"\"9RB@ggy_      j@Qg@@gp@@@@@##@@@$`     `^\"\"\"9n\"Q_\n"
	"                          `\"\"9RQ@@@gg_ =@@@@@@@@@@@@@#####@g             \"Q_\n"
	"                                `\"9B@@@@@@@@@@@@@@@@@@@#####L             \"b\n"
	"                              __jyygg@@@@@@@@@@@@@@@@@@@@@##F              \"b\n"
	"                         __xnRP\"$S**99999RP9R@@@@@@@@@@@@@@@f\n"
	"                      _x=^                   @@@@\"9R@@@@@@B^\n"
	"                    =\"`                      $^\"9@g_ `^\"^`\n"
	"                                             jc   9@g\n"
	"                                             jc    \"@g_\n"
	"                                             jL     \"RQ_\n"
	"                                              '       3@g\n"
	"                                                       \"Bg_\n"
	"                                                         3Q_\n"
	"                                                          \"R_\n"
	"                                                            3g\n"
	"                                                             \"q\n"
	"                                                              \"b_\n"
	"                                                                9_\n";
// clang-format on

static void print_logo(void) {
	for (const char *c = spider_logo; *c; c++) {
		if (*c == '#')
			eputs("#");
		else
			putc(*c);
	}
}

void kmain(void) {
	init_arch();
	putsnl("");
	print_logo();
	putsnl("\nWelcome to the Spider Os !\n");

	// Nothing left to do: _start halts the CPU when this func returns
}
