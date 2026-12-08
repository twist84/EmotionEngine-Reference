"""Original bounded fixtures for the pinned Fortran annotation preprocessor.

No upstream runtime is linked. The semantic demonstration uses a host-only
stub with explicitly sized arrays, not the PS2 copy microprogram.
"""
import pathlib
import subprocess
import sys
import tempfile

TAIL = "end program fixture"
COPY = "!$vu1 kernel(copy) dst(y) src(x) n(n)"
ADD = "!$vu1 kernel(add) dst(y) src(x) src2(z) n(n)"
MUL = "!$vu1 kernel(mul) dst(y) src(x) src2(z) n(n)"
SCALE = "!$vu1 kernel(scale) dst(y) src(x) scalar(s) n(n)"
DOT = "!$vu1 kernel(dot) dst(t) src(x) src2(z) n(n)"
COPY_CALL = "call vu1_copy_qwords(y, x, n)"
ADD_CALL = "call vu1_add_qwords(y, x, z, n)"
MUL_CALL = "call vu1_mul_qwords(y, x, z, n)"
SCALE_CALL = "call vu1_scale_qwords(y, x, s, n)"
DOT_CALL = "t = vu1_dot(x, z, n)"


def invoke(command, text=None):
    return subprocess.run(command, input=text, text=True, capture_output=True,
                          timeout=15, check=False)


def require(condition, label, result=None):
    if not condition:
        if result is not None:
            print(result.stdout, file=sys.stderr)
            print(result.stderr, file=sys.stderr)
        raise RuntimeError(label)


def loop(directive, body, header="do i = 1, n", end="end do"):
    return "\n".join([directive, header, *body, end])


def normalized(text):
    # Preserve all nonblank line text (except trailing Fortran padding).
    # Region normalization can leave blank lines where markers were removed.
    return [line.rstrip() for line in text.splitlines() if line.strip()]


def lexical_cases(executable):
    accepted = [
        ("copy-direct", COPY, [COPY_CALL]),
        ("add-direct", ADD, [ADD_CALL]),
        ("mul-direct", MUL, [MUL_CALL]),
        ("scale-direct", SCALE, [SCALE_CALL]),
        ("dot-direct", DOT, [DOT_CALL]),
        ("copy-loop", loop(COPY, ["  y(i) = x(i)"]), [COPY_CALL]),
        ("add-loop", loop(ADD, ["  y(i)=x(i)+z(i)"]), [ADD_CALL]),
        ("mul-loop", loop(MUL, ["  y(i)=x(i)*z(i)"]), [MUL_CALL]),
        ("scale-loop", loop(SCALE, ["  y(i)=x(i)*s"]), [SCALE_CALL]),
        ("region", "\n".join(["!$vu1 begin kernel(add)", "!$vu1 in(x) in(z)",
                             "!$vu1 out(y) n(n)", "do i=1,n",
                             "y(i)=x(i)+z(i)", "end do", "!$vu1 end"]),
         [ADD_CALL]),
        ("plain-passthrough", "print *, 42", ["print *, 42"]),
        ("upper-sentinel-passthrough", COPY.replace("!$vu1", "!$VU1"),
         [COPY.replace("!$vu1", "!$VU1")]),
        # Accepted by this source, not a statement of semantic validity.
        ("lower-bound-two", loop(COPY, ["y(i)=x(i)"], "do i=2,n"), [COPY_CALL]),
        ("repeated-assignment", loop(COPY, ["y(i)=x(i)", "y(i)=x(i)"]), [COPY_CALL]),
        ("empty-loop", loop(COPY, []), [COPY_CALL]),
        ("missing-region-end", "\n".join(["!$vu1 begin kernel(copy) in(x) out(y) n(n)",
                                          "do i=1,n", "y(i)=x(i)", "end do"]),
         [COPY_CALL]),
        ("duplicate-count", COPY + " n(m)", ["call vu1_copy_qwords(y, x, m)"]),
    ]
    rejected = [
        ("missing-count", COPY.replace(" n(n)", ""), "directive needs"),
        ("unknown-kernel", COPY.replace("kernel(copy)", "kernel(other)"), "unknown kernel"),
        ("missing-src2", ADD.replace(" src2(z)", ""), "needs src2()"),
        ("missing-scalar", SCALE.replace(" scalar(s)", ""), "needs scalar()"),
        ("wrong-final-bound", loop(COPY, ["y(i)=x(i)"], "do i=1,m"),
         "loop bound does not match"),
        ("explicit-stride", loop(COPY, ["y(i)=x(i)"], "do i=1,n,2"),
         "loop bound does not match"),
        ("wrong-body", loop(COPY, ["y(i)=x(i)+1"]), "loop body does not match"),
        ("dot-loop", loop(DOT, ["t=t+x(i)*z(i)"]), "does not support the loop form"),
        ("unknown-clause", COPY + " other(q)", "bad clause"),
    ]
    for label, source, expected in accepted:
        result = invoke([executable], source + "\n" + TAIL + "\n")
        require(result.returncode == 0 and not result.stderr and
                normalized(result.stdout) == [*expected, TAIL], label, result)
        print(f"lexical {label} accepted")
    for label, source, diagnostic in rejected:
        result = invoke([executable], source + "\n" + TAIL + "\n")
        require(result.returncode == 1 and diagnostic in result.stderr, label, result)
        print(f"lexical {label} rejected")


def semantic_case(executable, compiler, directory):
    # Four scalar elements vs four qwords. Both arrays have 16 elements,
    # so the host-only stub is fully bounded even for the substituted call.
    source = """program fixture
  implicit none
  integer, parameter :: n=4
  integer :: i, x(4*n), y(4*n)
  x = [(i,i=1,4*n)]
  y = -1
!$vu1 kernel(copy) dst(y) src(x) n(n)
  do i=1,n
    y(i)=x(i)
  end do
  print '(I0,1X,I0)', count(y /= -1), count(y == -1)
contains
  subroutine vu1_copy_qwords(dst,src,nq)
    integer, intent(in) :: nq, src(4*nq)
    integer, intent(out) :: dst(4*nq)
    dst=src
  end subroutine
end program fixture
"""
    result = invoke([executable], source)
    require(result.returncode == 0 and not result.stderr and COPY_CALL in result.stdout,
            "semantic substitution", result)
    counts = []
    for name, content, expected in [
        ("original", source, "4 12"),
        ("substituted", result.stdout, "16 0"),
    ]:
        path = directory / (name + ".f90")
        binary = directory / name
        path.write_text(content, encoding="utf-8")
        built = invoke([compiler, "-std=f2018", "-O0", "-fcheck=all",
                        str(path), "-o", str(binary)])
        require(built.returncode == 0, "compile " + name, built)
        run = invoke([str(binary)])
        require(run.returncode == 0 and run.stdout.strip() == expected,
                "execute " + name, run)
        counts.append(run.stdout.strip())
    print("semantic scalar-copy " + " ".join(counts))


if __name__ == "__main__":
    if len(sys.argv) != 3:
        raise SystemExit("usage: probe.py preprocessor gfortran")
    lexical_cases(sys.argv[1])
    with tempfile.TemporaryDirectory() as directory:
        semantic_case(sys.argv[1], sys.argv[2], pathlib.Path(directory))
