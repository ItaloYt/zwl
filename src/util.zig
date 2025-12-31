//! Contains multiple utilities to both wayland clients and
//! servers

const std = @import("std");
const client = @import("client.zig");

/// A C-implementation of multiple files/sockets functions in
/// a way that its use in zig is simplified. It was made to
/// complement the zig's file/socket functions
pub const fd = @import("fd");

/// Describes a `Proxy`'s/`Resource`'s interface, which
/// contains the interface's name, its version, its requests
/// and its events and is used within the marshaling and
/// unmarshaling machinery, and every interface from each
/// protocol should be defined by the scanner
pub const Interface = struct {
    name: []const u8,
    version: u32,
    requests: []const Message,
    events: []const Message,
};

/// Describes a message, which contains the message's name,
/// its signature(string representing its arguments) and
/// the argument interfaces(`null` for primitive types),
/// which is used within the marshaling and unmarshaling
/// machinery
pub const Message = struct {
    name: []const u8,
    signature: []const u8,
    types: []const ?*const Interface,
};

/// A union describing the multiple kinds of arguments the
/// wayland protocol supports, which is used within the
/// marshaling and unmarshaling machinery
pub const Argument = union(enum) {
    /// Marshaling an argument may fail
    pub const MarshalError = std.Io.Writer.Error || std.mem.Allocator.Error;

    /// Unmarshaling an argument may fail
    pub const UnmarshalError = error {
        CorruptedData,
        InvalidSignature,
    } || std.mem.Allocator.Error;

    int: i32,
    uint: u32,
    fixed: Fixed,
    string: ?[]const u8,
    object: u32,
    new_id: u32,
    array: []const u8,
    fd: FileDescriptor,

    /// Deinitialize an `Argument` initialized by the `unmarshal` function
    ///
    /// This is necessary because when you unmarshal an argument, it
    /// allocates memory depending on its type, so you call this function
    /// to guarantee that the allocated memory will be freed
    pub fn deinit(self: *Argument, allocator: std.mem.Allocator) void {
        switch (self.*) {
            .string => |str| if (str) |v| allocator.free(v),
            .array => |arr| allocator.free(arr),
            else => return,
        }
    }

    /// Returns the size of the argument in the `data` buffer, but since
    /// file descriptors are in the `files` buffer, this function returns
    /// 0 for file descriptors
    pub fn getSize(self: *const Argument) usize {
        return switch (self.*) {
            .int, .uint, .fixed, .object, .new_id, => return 4,
            .string => |str| if (str) |v| return aligned(5 + v.len, 4) else return 4, // 32-bit length + string data + sentinel + padding
            .array => |arr| return aligned(4 + arr.len, 4), // 32-bit length + array data + padding
            .fd => 0, // The file descriptors are in the ancilliary data
        };
    }

    // Marshals the argument into the wire format and adds paddings when needed
    pub fn marshal(self: *const Argument, allocator: std.mem.Allocator, writer: *std.Io.Writer, fds: *std.ArrayList(FileDescriptor)) MarshalError!void {
        switch (self.*) {
            .int => |value| try writer.writeInt(i32, value, .little),
            .uint, .object, .new_id => |value| try writer.writeInt(u32, value, .little),
            .fixed => |value| try writer.writeInt(u32, value.value, .little),
            .string => |v| {
                // null string
                if (v == null) {
                    try writer.writeInt(u32, 0, .little);
                    return;
                }

                // non-null string
                const str = v.?;

                try writer.writeInt(u32, @intCast(str.len + 1), .little); // null terminator

                try writer.writeSliceEndian(u8, str, .little);
                try writer.writeByte(0);

                // Align to 32-bit
                var pad = padding(@truncate(str.len + 1), 4);
                while (pad > 0) : (pad -= 1) try writer.writeByte(0);
            },
            .array => |arr| {
                try writer.writeInt(u32, @intCast(arr.len), .little);
                try writer.writeSliceEndian(u8, arr, .little);

                // Align to 32-bit
                var pad = padding(@truncate(arr.len), 4);
                while (pad > 0) : (pad -= 1) try writer.writeByte(0);
            },
            .fd => |file| try fds.append(allocator, file),
        }
    }

    /// Unmarshal an argument from raw data
    ///
    /// It allocates memory for string or array arguments, so you should call
    /// `deinit` on every argument returned by this function
    pub fn unmarshal(allocator: std.mem.Allocator, data: []const u8, fds: []const FileDescriptor, signature: u8) UnmarshalError!Argument {
        // Every argument has at least 4 bytes.
        if (data.len < 4) return UnmarshalError.CorruptedData;

        switch (signature) {
            'i' => return Argument { .int = std.mem.readInt(i32, data[0..4], .little) },
            'u' => return Argument { .uint = std.mem.readInt(u32, data[0..4], .little) },
            'o' => return Argument { .object = std.mem.readInt(u32, data[0..4], .little) },
            'n' => return Argument { .new_id = std.mem.readInt(u32, data[0..4], .little) },
            'f' => return Argument { .fixed = Fixed { .value = std.mem.readInt(u32, data[0..4], .little) } },
            's' => {
                const len: u32 = @intCast(std.mem.readInt(u32, data[0..4], .little));
                if (data.len - 4 < len) return UnmarshalError.CorruptedData;

                return Argument { .string = if (len > 0) try allocator.dupe(u8, data[4..len+3]) else null }; // Exclude null terminator
            },
            'a' => {
                const len: u32 = @intCast(std.mem.readInt(u32, data[0..4], .little));
                if (data.len - 4 < len) return UnmarshalError.CorruptedData;

                return Argument { .array = try allocator.dupe(u8, data[4..len+4]) };
            },
            'h' => return Argument { .fd = fds[0] },
            else => return UnmarshalError.InvalidSignature,
        }
    }
};

/// Represents a signed 24.8 decimal number, which has a sign bit
/// 23 bits of integer precision and 8 bits of decimal precision
///
/// You should use the helper functions to convert to/from `Fixed`
/// from/to other number types
pub const Fixed = struct {
    /// Raw value
    value: u32,

    pub fn toInt(self: Fixed) i32 {
        return @divTrunc(@as(i32, @bitCast(self.value)), 256);
    }

    pub fn fromInt(value: i32) Fixed {
        return .{
            .value = @bitCast(value * 256),
        };
    }

    pub fn toUint(self: Fixed) u32 {
        return self.value / 256;
    }

    pub fn fromUint(value: u32) Fixed {
        return .{
            .value = value * 256,
        };
    }

    pub fn toFloat(self: Fixed) f32 {
        const signed: i32 = @bitCast(self.value);
        return @as(f32, @floatFromInt(signed)) / 256;
    }

    pub fn fromFloat(value: f32) Fixed {
        return .{
            .value = @bitCast(@as(i32, @intFromFloat(value * 256))),
        };
    }
};

test "Fixed" {
    var f = Fixed.fromInt(-10);
    std.debug.print("fixed: value={}, int={}, uint={}, float={}\n", .{ f.value, f.toInt(), f.toUint(), f.toFloat() });

    f = Fixed.fromUint(25);
    std.debug.print("fixed: value={}, int={}, uint={}, float={}\n", .{ f.value, f.toInt(), f.toUint(), f.toFloat() });

    f = Fixed.fromFloat(12.56);
    std.debug.print("fixed: value={}, int={}, uint={}, float={}\n", .{ f.value, f.toInt(), f.toUint(), f.toFloat() });
}

/// Stores a singly linked list to all the existing proxies
/// in the client, so you can access them by its id
pub const Map = struct {
    /// Proxies list which is used to store all the existing
    /// proxies and to iterate over them
    ///
    /// This field is not intended to be used directly,
    /// as it can cause race-conditions
    proxies: std.SinglyLinkedList,

    /// Contains the proxy count(not really) and is used to
    /// assing new proxies' id
    ///
    /// This field is not inteded to be used, as it doesn't
    /// really represents the amount of existing proxies and
    /// modifying it can cause race-conditions
    proxyCount: u32,

    /// A mutex to prevent race-conditions from happening
    mutex: std.Thread.Mutex,

    /// Every map should be initialized using this field
    pub const init = Map {
        .proxies = .{},
        .proxyCount = 0,
        .mutex = .{},
    };

    /// Deinitialize a map initialized with the `init` field and
    /// deinitialize all the existing proxies
    ///
    /// This function is not thread-safe
    pub fn deinit(self: *Map) void {
        var iter = self.proxies.first;
        while (iter) |node| : (iter = node.next) {
            const proxy: *client.Proxy = @fieldParentPtr("node", node);
            proxy.deinit();
        }
    }

    /// Add a proxy to the list and return its new id
    ///
    /// This function is thread-safe
    pub fn addProxy(self: *Map, proxy: *client.Proxy) u32 {
        // Locks the mutex, because it changes the list and the
        // counter
        self.mutex.lock();
        defer self.mutex.unlock();

        self.proxies.prepend(&proxy.node);
        self.proxyCount += 1;
        return self.proxyCount;
    }

    /// Retrieve a proxy with the given id or `null` if none
    /// was found. If there were multiple proxies with the same
    /// id(a situation which must not happen), it would retrieve
    /// the proxy that was created first
    ///
    /// This function is thread-safe
    pub fn getProxy(self: *Map, id: u32) ?*client.Proxy {
        // Locks the mutex, because a proxy may be
        // being added or removed by the time this function
        // is called
        self.mutex.lock();
        defer self.mutex.unlock();

        var iter = self.proxies.first;
        while (iter) |node| : (iter = node.next) {
            const proxy: *client.Proxy = @fieldParentPtr("node", node);
            if (proxy.id == id) return proxy;
        }

        return null;
    }

    /// Remove the given proxy from the list
    ///
    /// This function is thread-safe
    pub fn removeProxy(self: *Map, proxy: *client.Proxy) void {
        // Locks the mutex, because a proxy may
        // be being retrieved or added by the time
        // this function is called
        self.mutex.lock();
        defer self.mutex.unlock();

        self.proxies.remove(&proxy.node);
    }
};

/// Represents a file descriptor which is compatible to `fd`
pub const FileDescriptor = fd.fd_t;

fn padding(value: u32, alignment: u32) u32 {
    return (alignment - (value % alignment)) % alignment;
}

fn aligned(value: usize, alignment: usize) usize {
    return (value + alignment - 1) / alignment * alignment;
}
