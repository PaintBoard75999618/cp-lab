define i32 @callee(i32 %aa) {
    %va = alloca i32
    store i32 %aa, i32* %va
    %t0 = load i32, i32* %va
    %t1 = mul i32 2, %t0
    ret i32 %t1
}

define i32 @main() {
  %t0 = call i32 @callee(i32 110)
  ret i32 %t0
}