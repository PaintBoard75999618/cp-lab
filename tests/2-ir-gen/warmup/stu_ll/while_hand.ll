define i32 @main() {
  %va = alloca i32
  %vi = alloca i32
  store i32 10, i32* %va
  store i32 0, i32* %vi
  br label %b1

b1:
  %t0 = load i32, i32* %vi
  %t1 = icmp slt i32 %t0, 10
  br i1 %t1, label %b2, label %b3

b2:
  %t2 = load i32, i32* %vi
  %t3 = add i32 %t2, 1
  store i32 %t3, i32* %vi
  %t4 = load i32, i32* %va
  %t5 = load i32, i32* %vi
  %t6 = add i32 %t4, %t5
  store i32 %t6, i32* %va
  br label %b1

b3:
  %t7 = load i32, i32* %va
  ret i32 %t7
}