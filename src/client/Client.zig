//! A `Client` represents a connection between the client
//! and the compositor. It does this through a unix socket
//! and it does not depends on the wayland's protocol xml
//!
//! A `Client` should be initialized with the `connect` or
//! `connectToFd` functions, and deinitialized with
//! `disconnect`, and since it doesn't depends on the protocol,
//! the user is responsible for initializing a `WlDisplay`
//! object

const std = @import("std");
const util = @import("../util.zig");
const Proxy = @import("Proxy.zig");
const EventQueue = @import("EventQueue.zig");

const Client = @This();

/// A connection to the compositor may fail
pub const ConnectionError = error {
    NoRuntimeDir,
    ConnectionFailed,
} || Proxy.InitError || std.mem.Allocator.Error;

// Sending a request or flushing the client may fail
pub const WriteError = error {
    WriteFailed,
};

// Reading events from the client may fail
pub const ReadError = error {
    ObjectNotFound,
    InvalidOpcode,
    ReadFailed,
} || util.Argument.UnmarshalError;

// A roundtrip to the client may fail
pub const RoundtripError = Proxy.InitError || Proxy.RequestError || WriteError || ReadError;

// Since the `Display` doesn't depends on the protocol,
// we need to hardcode the `sync` request and the `done`
// event from `WlCallback`, because they are necessary
// to `roundtrip`
const SyncRequest: u16 = 0;
const Callback = struct {
    pub const DoneEvent: u16 = 0;

    proxy: Proxy,
    done: bool,
};

/// The socket's file descriptor, which is used
/// to send and receive messages
///
/// This field is not intended to be used directly, as
/// its use can cause race-conditions
handle: util.FileDescriptor,

/// A map of all the objects between the compositor
/// and the client, it is used to track the existing
/// objects and to access proxies by their id
///
/// This field can be used directly as it is thread-safe
/// on its own, but it is usually accessed by the proxies
/// and the `Client`
objects: util.Map,

/// The default event queue as specified in the wayland
/// protocol, it is used by all the proxies that aren't
/// attached to a specific event queue
///
/// This field can be used directly as it is thread-safe
/// on its own
default: EventQueue,

/// A writer implementation that can be used to send
/// requests, it works by writing to the `data` buffer
/// in a thread-safe manner
///
/// This field is intended to be used directly
writer: std.Io.Writer,

/// The data buffer, which contains all the data that
/// hasn't been sent yet to the compositor
///
/// This field is not intended to be used directly, as
/// its use can cause race-conditions
data: std.ArrayList(u8),

/// The file descriptor buffer, which contains all the
/// file descriptors that hasn't been sent yet to the
/// compositor. It is needed a separate buffer for these,
/// since fd's are sent through the ancilliary buffer,
/// as described in the wayland protocol
///
/// This field is not intended to be used directly, as its
/// use can cause race-conditions
files: std.ArrayList(util.FileDescriptor),

/// A reference to the allocator which was used to
/// initialize the `Client`, since it is used very often
/// by the client
///
/// This field is not intended to be modified directly, as
/// its modification can cause race-conditions, so it should
/// be read-only and should be initialized by `Client.connect`
/// or `Client.connectToFd`
allocator: std.mem.Allocator,

/// A mutex which is used to avoid race-conditions while
/// writing to the `data` or `files` buffer
///
/// This field is not intended to be used directly
mutex: std.Thread.Mutex,

/// Create a `Client` connected to `name` or to the value
/// set by the environment variable `WAYLAND_DISPLAY` if
/// `name` is null
///
/// Wayland is a message based protocol, so a `Client` is
/// a way to send/receive messages to/from the compositor
/// through a socket which needs to be connected.
pub fn connect(allocator: std.mem.Allocator, name: ?[]const u8) ConnectionError!*Client {
    // The socket name may be null, so we use the path defined in `WAYLAND_DISPLAY`
    const endpoint = name orelse std.posix.getenv("WAYLAND_DISPLAY") orelse "wayland-0";

    // It is necessary to use an absolute path to connect
    // to the compositor socket, and since the endpoint may
    // be relative, we transform it to an absolute path using
    // the `XDG_RUNTIME_DIR` as a directory path for the endpoint
    var path: [:0]u8 = undefined;
    if (endpoint[0] == '/') path = try allocator.dupeZ(u8, endpoint)
    else {
        const dir = std.posix.getenv("XDG_RUNTIME_DIR") orelse return ConnectionError.NoRuntimeDir;

        path = try std.fmt.allocPrintSentinel(allocator, "{s}/{s}", .{ dir, endpoint }, 0);
    }
    defer allocator.free(path);

    // The socket needs to be created and connected to the compositor
    // before we pass it to `connectToFd`
    var fd: util.FileDescriptor = undefined;
    switch (util.fd.fd_socket_open(&fd, util.fd.FD_SOCKET_DOMAIN_UNIX, util.fd.FD_SOCKET_TYPE_STREAM)) {
        util.fd.FD_SOCKET_OPEN_STATUS_SUCCESS => {},
        else => |err| {
            std.log.debug("failed to open client socket: {s}", .{ util.fd.fd_socket_open_status_strings[err] });
            return ConnectionError.ConnectionFailed;
        },
    }

    const address: util.fd.fd_socket_address_unix_t = .{
        .name = path,
        .length = path.len + 1,
    };

    switch (util.fd.fd_socket_connect_unix(fd, &address)) {
        util.fd.FD_SOCKET_CONNECT_STATUS_SUCCESS => {},
        else => |err| {
            std.log.debug("failed to connect client socket: {s}", .{ util.fd.fd_socket_connect_status_strings[err] });
            return ConnectionError.ConnectionFailed;
        }
    }

    return connectToFd(allocator, fd);
}

/// Create a `Client` connected to a file descriptor that has
/// already been created and connected to the compositor
///
/// Wayland is a message based protocol, so a `Client` is
/// a way to send/receive messages to/from the compositor
/// through a socket which needs to be connected.
pub fn connectToFd(allocator: std.mem.Allocator, fd: util.FileDescriptor) ConnectionError!*Client {
    const self = try allocator.create(Client);
    errdefer allocator.destroy(self);

    self.handle = fd;

    self.objects = util.Map.init;
    errdefer self.objects.deinit();

    self.default = EventQueue.init;
    errdefer self.default.deinit(allocator);

    self.writer = .{
        .buffer = &.{},
        .vtable = &.{
            .drain = drain,
        },
    };

    self.data = try std.ArrayList(u8).initCapacity(allocator, 1);
    errdefer self.data.deinit(allocator);

    self.files = try std.ArrayList(util.FileDescriptor).initCapacity(allocator, 1);
    errdefer self.files.deinit(allocator);

    self.allocator = allocator;

    self.mutex = .{};

    return self;
}

// Disconnect a `Client` returned by `connect` or
// `connectToFd`
//
// This function is necessary to deinitialize all
// the objects allocated by the Client and to
// destroy all the objects the client created.
//
// This function is thread-safe
pub fn disconnect(self: *Client) void {
    self.mutex.lock();

    self.default.deinit(self.allocator);
    self.objects.deinit();
    util.fd.fd_shutdown(self.handle);
    util.fd.fd_close(self.handle);

    self.files.deinit(self.allocator);
    self.data.deinit(self.allocator);

    self.mutex.unlock();
    self.allocator.destroy(self);
}

/// Read all events currently available
///
/// The wayland protocol is message-based, so this
/// function is important to the client, since it
/// is responsible for processing all the incoming
/// events from the compositor and for directing
/// them to the right `EventQueue`'s
///
/// This function is thread-safe
pub fn readEvents(self: *Client) ReadError!void {
    while (true) {
        // Try to peek at least a header, if there isn't any
        // messages(WOULD_BLOCK) or there's not enough data
        // to form a valid header, we return, since there's
        // no event to be read yet
        var header: [8]u8 = undefined;
        var count: usize = undefined;
        switch (util.fd.fd_socket_receive_fds_unix(self.handle, &header, header.len, null, 0, util.fd.FD_SOCKET_RECEIVE_MODE_PEEK, null, &count, null)) {
            util.fd.FD_SOCKET_RECEIVE_STATUS_SUCCESS => {},
            util.fd.FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK => break,
            else => |err| {
                std.log.debug("failed to read events: {s}", .{ util.fd.fd_socket_receive_status_strings[err] });
                return ReadError.ReadFailed;
            }
        }

        if (count < 8) break;

        // Process the header, since we need to get the proxy object,
        // the opcode for the event and the arguments
        var event: EventQueue.Event = undefined;
        event.proxy = self.objects.getProxy(std.mem.readInt(u32, header[0..4], .little)) orelse return ReadError.ObjectNotFound;

        event.opcode = std.mem.readInt(u16, header[4..6], .little);
        if (event.opcode >= event.proxy.interface.events.len) return ReadError.InvalidOpcode;

        const ev = event.proxy.interface.events[event.opcode];

        event.args = std.ArrayList(util.Argument).empty;
        errdefer {
            for (event.args.items) |*item| item.deinit(self.allocator);

            event.args.deinit(self.allocator);
        }
        
        // Now we read the full message(including the header), because it is guaranteed by
        // the wayland protocol that the file descriptors are within the entire message,
        // that way we don't need to account if a certain amount of them are at the header
        // (which we would get using PEEK/READ) or at the message payload
        var fd_count: u32 = 0;
        for (ev.signature) |s| { if (s == 'h') fd_count += 1; }

        var fds = try self.allocator.alloc(util.FileDescriptor, fd_count);
        defer self.allocator.free(fds);

        const size = std.mem.readInt(u16, header[6..8], .little);

        const data = try self.allocator.alloc(u8, size);
        defer self.allocator.free(data);
        
        switch (util.fd.fd_socket_receive_fds_unix(self.handle, data.ptr, data.len, fds.ptr, fds.len, util.fd.FD_SOCKET_RECEIVE_MODE_READ_ALL, null, null, null)) {
            util.fd.FD_SOCKET_RECEIVE_STATUS_SUCCESS => {},
            else => |err| {
                std.log.debug("failed to read events: {s}", .{ util.fd.fd_socket_receive_status_strings[err] });
                return ReadError.ReadFailed;
            }
        }

        // Based on the event's signature, we can
        // predict data format and unmarshal each
        // argument correctly
        var offset: usize = 8; // skip header
        var fd_index: usize = 0;
        for (ev.signature) |s| {
            if (s == '?') continue;
            if (data.len - offset < 4) return ReadError.ReadFailed;

            var arg = try util.Argument.unmarshal(self.allocator, data[offset..], fds[fd_index..], s);
            errdefer arg.deinit(self.allocator);

            try event.args.append(self.allocator, arg);

            offset += arg.getSize();
            if (s == 'h') fd_index += 1;
        }

        if (event.proxy.queue) |queue| try queue.append(self.allocator, event)
        else try self.default.append(self.allocator, event);
    }
}

// Send all pending requests to the compositor
//
// Since all requests are buffered instead of
// being sent right away, this method is
// necessary to send all the requests at the same
// time
//
// This function is thread-safe
pub fn flush(self: *Client) WriteError!void {
    self.mutex.lock();
    defer self.mutex.unlock();

    while(true) switch (util.fd.fd_socket_send_fds_unix(self.handle, self.data.items.ptr, self.data.items.len, self.files.items.ptr, self.files.items.len, null)) {
        util.fd.FD_SOCKET_SEND_STATUS_SUCCESS => break,
        util.fd.FD_SOCKET_SEND_STATUS_WOULD_BLOCK => continue,
        else => |err| {
            std.log.debug("failed to flush client data: {s}", .{ util.fd.fd_socket_send_status_strings[err] });
            return WriteError.WriteFailed;
        }
    };

    self.data.clearAndFree(self.allocator);
    self.files.clearAndFree(self.allocator);
}

/// Write file descriptors to the ancilliary data
///
/// The `std.Io.Writer` interface doesn't have
/// any methods to send file descriptors through
/// ancilliary data, so this function help us
/// doing that
///
/// This function is thread-safe
pub fn writeFiles(self: *Client, files: []const util.FileDescriptor) std.Io.Writer.Error!void {
    self.mutex.lock();
    defer self.mutex.unlock();

    self.files.appendSlice(self.allocator, files) catch return std.Io.Writer.Error.WriteFailed;
}

/// Write a file descriptor to the ancilliary data
///
/// The `std.Io.Writer` interface doesn't have
/// any methods to send file descriptors through
/// ancilliary data, so this function help us
/// doing that
///
/// This function is thread-safe
pub fn writeFile(self: *Client, file: util.FileDescriptor) std.Io.Writer.Error!void {
    return self.writeFiles(&.{ file });
}

/// Dispatches the default queue
///
/// Simple helper function to dispatch the
/// default queue, but the client can call
/// the `dispatch` function directly on the
/// default queue(the `default` field)
///
/// This function is thread-safe
pub fn dispatch(self: *Client) void {
    self.default.dispatch(self.allocator);
}

/// Flush all requests, then keep reading events until all of them
/// are processed and dispatched in their queues
///
/// A helper function to conveniently process the pending requests
/// and the incoming events and to dispatch the specified queues
///
/// This function is thread-safe
pub fn roundtripQueues(self: *Client, display: *Proxy, queues: []const *EventQueue) RoundtripError!void {
    // Since the `Client` doesn't depends on the protocol,
    // it is necessary to hardcode the `WlDisplay`'s `sync`
    // request and the `WlCallback`'s `done` event
    var callback: Callback = undefined;
    callback.done = false;
    try callback.proxy.init(self, &.{
        .name = "wl_callback",
        .version = 1,
        .requests = &.{},
        .events = &.{
            .{ .name = "done", .signature = "u", .types = &.{ null } },
        },
    }, syncHandler);
    defer callback.proxy.deinit();

    try display.marshal(SyncRequest, &.{
        .{ .new_id = callback.proxy.id },
    });

    while (!callback.done) {
        try self.flush();
        try self.readEvents();
        for (queues) |queue| queue.dispatch(self.allocator);
        self.dispatch();
    }
}

/// Flush all requests, then keep reading events until all of them
/// are processed and dispatch the default queue
///
/// A helper function to conveniently process the pending requests
/// and the incoming events and to dispatch the default queue
///
/// This function is thread-safe
pub fn roundtrip(self: *Client, display: *Proxy) RoundtripError!void {
    return self.roundtripQueues(display, &.{});
}

/// This function is used as the `drain` implementation to the
/// client's writer, and it should be thread-safe because it
/// uses the `data` buffer
fn drain(w: *std.Io.Writer, data: []const []const u8, splat: usize) std.Io.Writer.Error!usize {
    const self: *Client = @fieldParentPtr("writer", w);

    self.mutex.lock();
    defer self.mutex.unlock();

    var size: usize = 0;
    for (data[0..data.len-1]) |items| {
        self.data.appendSlice(self.allocator, items) catch return std.Io.Writer.Error.WriteFailed;
        size += items.len;
    }

    for (0..splat) |_| {
        self.data.appendSlice(self.allocator, data[data.len - 1]) catch return std.Io.Writer.Error.WriteFailed;
        size += data[data.len - 1].len;
    }

    return size;
}

/// The handler for the hardcoded callback interface
fn syncHandler(proxy: *Proxy, opcode: u16, _: std.ArrayList(util.Argument)) void {
    const callback: *Callback = @fieldParentPtr("proxy", proxy);

    switch (opcode) {
        Callback.DoneEvent => callback.done = true,
        else => unreachable,
    }
}
