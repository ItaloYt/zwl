const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    // The wayland-core and all the clients need a file
    // handling utils to complement the zig filesystem
    // code
    const fd = b.addTranslateC(.{
        .root_source_file = b.path("src/file.h"),
        .target = target,
        .optimize = optimize,
    });
    
    const wayland = b.addModule("wayland-core", .{
        .root_source_file = b.path("src/wayland.zig"),
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });
    wayland.addImport("fd", fd.createModule());
    wayland.addCSourceFile(.{ .file = b.path("src/file.c") });

    // The scanner needs the `zxml` dependency to process xml
    // files
    const zxml = b.dependency("zxml", .{
        .target = target,
        .optimize = optimize,
    });

    const scanner = b.addExecutable(.{
        .name = "zwl-scanner",
        .version = .{ .major = 1, .minor = 0, .patch = 0 },
        .root_module = b.createModule(.{
            .root_source_file = b.path("src/scanner.zig"),
            .target = target,
            .optimize = optimize,
        }),
    });
    scanner.root_module.addImport("zxml", zxml.module("zxml"));

    b.installArtifact(scanner);
}
