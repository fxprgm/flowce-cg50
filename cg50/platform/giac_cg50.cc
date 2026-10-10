// giac's break check on the CG50 (kglobal.cc has the CE's, which reads the CE's ports).
#include <stdint.h>
extern "C" int cg50_break(void);
extern "C" void cg50_flush(void);
namespace giac {
  extern volatile bool ctrl_c, interrupted;
  bool (*control_c_hook)() = 0;
  void set_abort() {}
  void clear_abort() {}
  void control_c() {
    static unsigned n;
    if (++n & 0xff) return; // cheap: giac calls it in its inner loops
    if (cg50_break() || (control_c_hook && control_c_hook())) {
      ctrl_c = true; interrupted = true;
    }
  }
}
