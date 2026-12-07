# Reproducibility and publication scope

This repository contains the Elish board configuration, port-specific source,
build/check scripts and the dated bring-up checkpoint. It does not contain
vendor firmware, Apple IPSW contents, generated device-tree binaries, boot
images, local build products or raw device captures. Provide those inputs from
their respective sources when following the build instructions.
Generated GPU firmware arrays are excluded as well.

The experimental sources are published for review. The checkpoint records
which hardware results were observed and which remain unverified; a successful
build or boot must not be inferred from source presence alone.

UEFI board sources are maintained in the separate `elish-uefi` overlay
repository. The pinned upstream checkout and vendor firmware inputs must be
provided locally as described there.
