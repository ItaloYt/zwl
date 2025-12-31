//! The wayland xml protocols don't have any import tags,
//! so it is user's responsability to provide the dependencies,
//! so this structure receives a list of xml protocols to use
//! as imports and generates a map of all its symbols, that way
//! you'll know from which protocols each symbol is
//!
//! It is a map of all the symbols from all the given
//! protocols

const std = @import("std");
const zxml = @import("zxml");
const parser = @import("parser.zig");
const tree = @import("tree.zig");

const Dependencies = @This();

/// A single dependency symbol, it may be an interface or an enum
pub const Dependency = union(enum) {
    /// When a symbol is an interface, it is only
    /// needed the namespace(same thing as protocol)
    /// from where it came
    interface: []const u8,

    /// When a symbol is an enum, it is needed
    /// the namespace and a flag to indicate if
    /// it is a bitfield
    @"enum": struct {
        namespace: []const u8,
        bitfield: bool,
    },
};

/// List containing all the symbol's names. It
/// is used to retrieve a dependency by its name
/// or to verify if a dependency exists
keys: std.ArrayList([]const u8),

/// List containing all the protocol's names. It
/// is used as the namespace in the dependencies
names: std.ArrayList([]const u8),

/// Map containing the dependencies by key(the ones from `keys`)
symbols: std.StringHashMap(Dependency),

/// Initialize the dependencies map with the given imports and with
/// the current protocol(which is necessary to understand if the symbol
/// is from the current protocol or from another one). It allocates
/// memory to hold the `keys`, the `names` and the `symbols`, so it
/// is necessary to call `deinit` to free all the memory
pub fn init(allocator: std.mem.Allocator, current: []const u8, imports: []const []const u8) !Dependencies {
    var self: Dependencies = .{
        .keys = std.ArrayList([]const u8).empty,
        .names = std.ArrayList([]const u8).empty,
        .symbols = std.StringHashMap(Dependency).init(allocator),
    };
    errdefer {
        self.symbols.deinit();

        for (self.names.items) |item| allocator.free(item);
        self.names.deinit(allocator);

        for (self.keys.items) |item| allocator.free(item);
        self.keys.deinit(allocator);
    }

    try self.addImportInternal(allocator, current, true);

    for (imports) |import| try self.addImport(allocator, import);

    return self;
}

/// Add an import to the dependencies list
pub fn addImport(self: *Dependencies, allocator: std.mem.Allocator, import: []const u8) !void {
    return self.addImportInternal(allocator, import, false);
}

/// Add an import to the dependencies list with a flag that indicates
/// if the import is the current protocol or not
fn addImportInternal(self: *Dependencies, allocator: std.mem.Allocator, import: []const u8, current: bool) !void {
    // Open the file, read it, then process its informations and retrieve
    // them in a convenient way with a tree
    const input = try std.fs.cwd().openFile(import, .{});
    defer input.close();

    var interface = input.reader(&.{});
    const reader = &interface.interface;

    const buffer = try reader.allocRemaining(allocator, .unlimited);
    defer allocator.free(buffer);

    var xml = try zxml.parse(buffer, allocator);
    defer xml.deinit(allocator);

    var parsed = try parser.parse(&xml.element, allocator, parser.Protocol);
    defer parsed.deinit(allocator);

    var protocol = try tree.Protocol.init(&parsed, allocator);
    defer protocol.deinit(allocator);

    // It is useful to add a dot('.') after the protocols name since it
    // is an import, so the user may just prepend the name without having
    // to verify if the symbol is from the current protocol or not. If it
    // is from the current protocol, the name is just an empty string(""),
    // because there's no need to import any symbols from the current protocol,
    // so there's no import
    const name = if (!current) try std.fmt.allocPrint(allocator, "{s}.", .{ protocol.name }) else try allocator.dupe(u8, "");
    errdefer allocator.free(name);

    for (protocol.interfaces) |i| {
        const ikey = try allocator.dupe(u8, i.name);
        errdefer allocator.free(ikey);

        try self.symbols.put(ikey, .{ .interface = name });

        for (i.enums) |e| {
            // It is necessary to prepend the enum name with the interface name
            // to know where it came from
            const ekey = try std.fmt.allocPrint(allocator, "{s}.{s}", .{ i.name, e.name });
            errdefer allocator.free(ekey);

            try self.symbols.put(ekey, .{ .@"enum" = .{ .namespace = name, .bitfield = e.bitfield } });

            try self.keys.append(allocator, ekey);
        }

        try self.keys.append(allocator, ikey);
    }

    try self.names.append(allocator, name);
}

/// Deinitialize a dependencies map initialized with `init`,
/// freeing all the allocated memory
pub fn deinit(self: *Dependencies, allocator: std.mem.Allocator) void {
    self.symbols.deinit();

    for (self.names.items) |item| allocator.free(item);
    self.names.deinit(allocator);

    for (self.keys.items) |item| allocator.free(item);
    self.keys.deinit(allocator);
}

/// Retrieves the dependency with the given key, or `null` if none
/// was found
pub fn get(self: *const Dependencies, key: []const u8) ?Dependency {
    return self.symbols.get(key);
}
