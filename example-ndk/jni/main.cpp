#include <cstdio>
#include <cstring>
#include <iostream>

static int opaque_add(int a, int b) {
  int x = a;
  int y = b;
  int t1 = (x + y) ^ 0x1357;
  int t2 = (t1 - 0x1357);
  return t2;
}

static int mixed_logic(int v) {
  int r = v;
  r = (r ^ 0x5A5A5A5A) + 17;
  r = (r & 0x7FFFFFFF) | 0x10;
  r = (r - 9) ^ 0x10203040;
  return r;
}

typedef int (*CalcFn)(int, int);

static int mul_like(int a, int b) {
  int s = 0;
  for (int i = 0; i < b; ++i) {
    s = opaque_add(s, a);
  }
  return s;
}

int main() {
  printf("Hello, World!1\n");
  std::cout << "Hello, World!2" << std::endl;
  const char *banner = "OLLVM NDK test: sobf/fla/sub/icall/ibr/igv";
  std::printf("%s\n", banner);

  int a = 7;
  int b = 11;

  int sum = opaque_add(a, b);
  int mix = mixed_logic(sum);

  CalcFn fn = &mul_like;
  int mul = fn(3, 6);

  char msg[64];
  std::snprintf(msg, sizeof(msg), "sum=%d mix=%d mul=%d", sum, mix, mul);
  std::puts(msg);

  const char *k = "obfuscation-check";
  if (std::strlen(k) > 5 && mul > 0) {
    std::puts("PASS");
    return 0;
  }
  std::puts("FAIL");
  return 1;
}
