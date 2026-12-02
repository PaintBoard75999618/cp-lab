define i32 @main() {
  %va = alloca [10 x i32]
  %t0 = getelementptr [10 x i32], [10 x i32]* %va, i32 0, i32 0
  store i32 10, i32* %t0
  %t1 = getelementptr [10 x i32], [10 x i32]* %va, i32 0, i32 1
  %t2 = getelementptr [10 x i32], [10 x i32]* %va, i32 0, i32 0
  %t3 = load i32, i32* %t2
  %t4 = mul i32 %t3, 2
  store i32 %t4, i32* %t1
  %t5 = getelementptr [10 x i32], [10 x i32]* %va, i32 0, i32 1
  %t6 = load i32, i32* %t5
  ret i32 %t6
}