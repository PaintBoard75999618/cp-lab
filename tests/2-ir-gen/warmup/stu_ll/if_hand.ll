define i32 @main() {
  %va = alloca float
  store float 0x40163851E0000000, float* %va
  %t0 = load float, float* %va
  %t1 = sitofp i32 1 to float
  %t2 = fcmp ugt float %t0, %t1
  br i1 %t2, label %b1, label %b2

b1:
  ret i32 233

b2:
  ret i32 0
}