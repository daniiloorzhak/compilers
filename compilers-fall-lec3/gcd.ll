@.str = private unnamed_addr constant [18 x i8] c"gcd(12, 15) = %d\0A\00", align 1

declare i32 @printf(ptr, ...)

define i32 @gcd(i32 %a0, i32 %b0) {
entry:
  br label %while.cond

while.cond:
  %a = phi i32 [ %a0, %entry ], [ %b, %while.body ]
  %b = phi i32 [ %b0, %entry ], [ %t, %while.body ]
  %cond = icmp ne i32 %b, 0
  br i1 %cond, label %while.body, label %while.end

while.body:
  %t = srem i32 %a, %b
  br label %while.cond

while.end:
  ret i32 %a
}

define i32 @main() {
entry:
  %g = call i32 @gcd(i32 12, i32 15)
  %fmt = getelementptr inbounds [18 x i8], ptr @.str, i64 0, i64 0
  %unused = call i32 (ptr, ...) @printf(ptr %fmt, i32 %g)
  ret i32 0
}
