//! A Proxy represents an object in the client-side of
//! the wayland protocol, its purpose is to process
//! messages(requests and events) between the compositor
//! and the client
//!
//! Since a Proxy initialized with `init` must be valid until
//! `deinit` is called, it is usually used as a field in a
//! structure(the interface) that is allocated at the heap.
//! That way you can retrieve the interface using only the proxy's
//! pointer through the `@fieldParentPtr` builtin function

const std = @import("std");
const util = @import("../util.zig");
const Client = @import("Client.zig");
const EventQueue = @import("EventQueue.zig");

const Proxy = @This();

/// The initialization of a proxy may fail
pub const InitError = error {
    InitFailed,
} || std.mem.Allocator.Error;

/// The marshaling of a request may fail
pub const MarshalError = error {
    InvalidOpcode,
    InvalidArgumentList,
    InvalidArgument,
} || std.Io.Writer.Error || util.Argument.MarshalError || Client.WriteError;

/// The unmarshaling of an event may fail
pub const UnmarshalError = error {
    UnmarshalFailed,
    ProxyNotFound,
};

/// Sending a request may fail
pub const RequestError = error {
    UnsupportedVersion,
} || InitError || MarshalError || std.mem.Allocator.Error;

/// Represents the type every event handler should have
pub const EventHandler = *const fn(proxy: *Proxy, opcode: u16, args: std.ArrayList(util.Argument)) void;

/// Every object has an id assigned to it, and since every
/// object at the client-side is represented by a `Proxy`,
/// every `Proxy` has an id too, which can be used to refer
/// to it in the messages(requests or events)
///
/// This field is intended to be read directly and shouldn't
/// be modified, as it can cause race-conditions and because it
/// must be constant between the whole `Proxy`'s lifetime. It
/// should be initialized by the `init` function
id: u32,

/// The compositor and the client may have different versions of the
/// same interface, so this field allows to check if the request/event
/// matches the compositor version
///
/// This field is intended to be read directly and shouldn't
/// be modified, as it can cause race-conditions and because it
/// must be constant between the whole `Proxy`'s lifetime. If
/// the version must be different than the current Interface's
/// version, it should be set right after the `init` function
/// as in the example:
///
/// ```zig
/// var proxy = try Proxy.init(client, &myInterface, myHandler);
/// errdefer proxy.deinit();
///
/// proxy.version = @min(proxy.version, desiredVersion);
/// ```
version: u32,

/// A reference to the client, which is used to send the
/// marshaled requests
///
/// This field is intended to be read directly and shouldn't
/// be modified, as it can cause race-conditions and because it
/// must be constant between the whole `Proxy`'s lifetime. It
/// should be initialized using the `init` function
client: *Client,

/// A reference to the interface this proxy should use when
/// marshaling requests
///
/// This field is intended to be read directly and shouldn't
/// be modified, as it can cause race-conditions and because it
/// must be constant between the whole `Proxy`'s lifetime. It
/// should be initialized using the `init` function
interface: *const util.Interface,

/// This fields marks this proxy as an element in the 
/// `Map.proxies` list, which can be used to retrieve a proxy
/// using only its id
///
/// This field is not intended to be used directly and it
/// should be initialized by the `init` function
node: std.SinglyLinkedList.Node,

/// Every proxy needs an event handler function, because it
/// is used to call the right events from the listeners
/// using the right interface
///
/// This field is not intended to be used directly and it
/// should be initialized by the `init` function
handler: EventHandler,

/// The queue this proxy is attached to. That way the
/// events are dispatched from the right queue
///
/// This field is intended to be used directly, but it
/// should be set right after the proxy's initialization,
/// since it can cause race-conditions
///
/// A value of `null` means this proxy is attached to
/// the default queue
queue: ?*EventQueue,

/// Initialize a proxy with the supplied parameters and add it
/// to the objects map of the `client`. This function should
/// be the only way to initialize a proxy, and the only values
/// that may be modified right after the call to this function
/// are the `version` and `queue` fields
///
/// The owner of the proxy should call `deinit` to destroy this
/// proxy
pub fn init(self: *Proxy, client: *Client, interface: *const util.Interface, handler: EventHandler) InitError!void {
    self.client = client;
    self.interface = interface;
    self.handler = handler;
    self.node = .{};

    self.version = interface.version;
    self.queue = null;

    self.id = client.objects.addProxy(self);
}

/// Deinitialize a proxy initialized by the `init` function. It
/// removes this proxy from the object map of the client
pub fn deinit(self: *Proxy) void {
    self.client.objects.removeProxy(self);
}

/// Marshals the request and writes it on the client
///
/// This function converts a request into the wire format and writes
/// it to the stream buffer.
///
/// The opcode is an index to the requests field in the proxy's
/// interface and the argument types need to be compatible with the
/// signature provided in the same interface.
///
/// Message format:
/// header:
/// - sender's object id - u32
/// - request opcode - u16
/// - message size in bytes - u16
/// payload:
/// - arguments aligned with u32
pub fn marshal(self: *Proxy, opcode: u16, args: []const util.Argument) MarshalError!void {
    // Creates an allocating writer and a file descriptor array list, so,
    // if there's any error on the request, none of it is written
    // in the client
    var message = std.Io.Writer.Allocating.init(self.client.allocator);
    defer message.deinit();

    const writer = &message.writer;

    var fds = std.ArrayList(util.FileDescriptor).empty;
    defer fds.deinit(self.client.allocator);

    if (opcode >= self.interface.requests.len) return MarshalError.InvalidOpcode;

    const request = self.interface.requests[opcode];
    if (args.len != request.types.len) return MarshalError.InvalidArgumentList;

    // Write the header of the message
    try writer.writeInt(u32, self.id, .little);
    try writer.writeInt(u16, opcode, .little);

    // Message size in bytes. Starting with 8 bytes from the header
    var size: u16 = 8;
    
    // Validate the arguments and calculate the message size.
    var index: u32 = 0;
    for (request.signature) |s| {
        switch (s) {
            'i' => if (!std.mem.eql(u8, @tagName(args[index]), "int")) return MarshalError.InvalidArgument,
            'u' => if (!std.mem.eql(u8, @tagName(args[index]), "uint")) return MarshalError.InvalidArgument,
            'f' => if (!std.mem.eql(u8, @tagName(args[index]), "fixed")) return MarshalError.InvalidArgument,
            's' => if (!std.mem.eql(u8, @tagName(args[index]), "string")) return MarshalError.InvalidArgument,
            'o' => if (!std.mem.eql(u8, @tagName(args[index]), "object")) return MarshalError.InvalidArgument,
            'n' => if (!std.mem.eql(u8, @tagName(args[index]), "new_id")) return MarshalError.InvalidArgument,
            'a' => if (!std.mem.eql(u8, @tagName(args[index]), "array")) return MarshalError.InvalidArgument,
            'h' => if (!std.mem.eql(u8, @tagName(args[index]), "fd")) return MarshalError.InvalidArgument,
            else => continue,
        }
        
        size += @truncate(aligned(args[index].getSize(), 4));
        index += 1;
    }

    try writer.writeInt(u16, size, .little);

    for (args) |arg| try arg.marshal(self.client.allocator, writer, &fds);

    try self.client.writer.writeAll(message.written());
    try self.client.writeFiles(fds.items);
}

fn aligned(value: usize, alignment: usize) usize {
    return (value + alignment - 1) / alignment * alignment;
}
