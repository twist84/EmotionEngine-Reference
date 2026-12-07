// Original reference interoperability fixture; compiled only in the isolated peer checkout.
package vusim

import (
    "fmt"
    "math"
    "os"
    "strings"
    "testing"
)

func TestReferenceScopedObservation(t *testing.T) {
    path := os.Getenv("EE_REFERENCE_VCL_OUTPUT")
    if path == "" {
        t.Fatal("missing output path")
    }
    out, err := os.Create(path)
    if err != nil {
        t.Fatal(err)
    }
    defer out.Close()
    run := func(body string, a, b [4]float32, wantCycles int) *VM {
        t.Helper()
        vm, err := New(strings.NewReader(".vu\n" + body + "\nnop[e] nop\nnop nop\n"))
        if err != nil {
            t.Fatal(err)
        }
        vm.VF[2], vm.VF[3], vm.VF[5] = a, b, [4]float32{8,8,8,8}
        if !vm.Run(100, 1) || vm.Err != nil || len(vm.Kicks) != 0 ||
            len(vm.pending) != 0 || vm.Cycle != wantCycles {
            t.Fatalf("incomplete or unexpected observation: cycles=%d pending=%d kicks=%d err=%v", vm.Cycle, len(vm.pending), len(vm.Kicks), vm.Err)
        }
        return vm
    }
    for mask := 1; mask < 16; mask++ {
        var lanes strings.Builder
        for i, lane := range "xyzw" {
            if mask & (8 >> i) != 0 {
                lanes.WriteRune(lane)
            }
        }
        vm := run("add."+lanes.String()+" vf05, vf02, vf03 nop", [4]float32{2,-3,4,1}, [4]float32{-2,1,2,1}, 7)
        _, err = fmt.Fprintf(out, "add %d %08x %08x %08x %08x %08x %08x\n", mask,
            math.Float32bits(vm.VF[5][0]), math.Float32bits(vm.VF[5][1]), math.Float32bits(vm.VF[5][2]),
            math.Float32bits(vm.VF[5][3]), vm.MAC, vm.Stat)
        if err != nil {
            t.Fatal(err)
        }
    }
    for i, pair := range [][2]float32{{4,2},{1,0},{0,0},{-1,0}} {
        vm := run("nop div Q, vf02x, vf03x\nnop waitq", [4]float32{pair[0]}, [4]float32{pair[1]}, 14)
        _, err = fmt.Fprintf(out, "div %d %08x %08x\n", i, math.Float32bits(vm.Q), vm.Stat)
        if err != nil {
            t.Fatal(err)
        }
    }
    if err := out.Sync(); err != nil {
        t.Fatal(err)
    }
}
