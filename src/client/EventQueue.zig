//! A queue for the events the client receives.
//!
//! `EventQueue`'s are intended to be used across multiple threads
//! and should be initialized with `EventQueue.init` and deinitialized
//! with the `deinit` function

const std = @import("std");
const util = @import("../util.zig");
const Proxy = @import("Proxy.zig");

const EventQueue = @This();

/// Appending an event may fail
pub const Error = std.mem.Allocator.Error;

/// Represents a pending event(one that
/// hasn't been dispatched) and its
/// used to call the right event handlers
/// at the right proxies with the
/// right arguments
pub const Event = struct {
    /// The proxy which this event refers to.
    /// It is used to call the event handler
    proxy: *Proxy,

    /// The opcode which this event refers to.
    /// It specifies the event at the `proxy`
    opcode: u16,

    /// The arguments this event receives
    args: std.ArrayList(util.Argument),
};

/// Every `EventQueue` should be initialized with this value
pub const init: EventQueue = .{
    .events = std.ArrayList(Event).empty,
    .mutex = .{},
};

/// Events need to be constantly appended and dispatched
/// so this `ArrayList` holds all the events that haven't
/// been dispatched yet on this queue.
///
/// This field is not intended to be used directly, as it
/// can cause race-conditions
events: std.ArrayList(Event),

/// `EventQueue`'s can be used between multiple threads,
/// so this mutex makes sure there are no race-conditions
///
/// This field is not intended to be used directly.
mutex: std.Thread.Mutex,

/// Deinitialize a `EventQueue` initialized with `EventQueue.init`,
/// since the remaining events arguments need to be deinitialized and
/// the event list needs to be deinitialized too
///
/// This function is thread-safe
pub fn deinit(self: *EventQueue, allocator: std.mem.Allocator) void {
    self.mutex.lock();
    defer self.mutex.unlock();

    for (self.events.items) |*event| {
        for (event.args.items) |*arg| arg.deinit(allocator);
        event.args.deinit(allocator);
    }

    self.events.deinit(allocator);
}

/// Appends an event to the events list, so it can be dispatched later
///
/// This function is thread-safe
pub fn append(self: *EventQueue, allocator: std.mem.Allocator, event: Event) Error!void {
    self.mutex.lock();
    defer self.mutex.unlock();

    try self.events.append(allocator, event);
}

/// Dispatches all the pending events in this queue to their right handlers
///
/// This function is thread-safe
pub fn dispatch(self: *EventQueue, allocator: std.mem.Allocator) void {
    self.mutex.lock();
    defer self.mutex.unlock();

    for (self.events.items) |*event| {
        event.proxy.handler(event.proxy, event.opcode, event.args);

        for (event.args.items) |*arg| arg.deinit(allocator);
        event.args.deinit(allocator);
    }

    self.events.clearAndFree(allocator);
}
