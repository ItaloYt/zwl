//! The `parser` parses the matched information from the `zxml`, but it does not
//! retrieves it in a simple and convenient way, so this namespace does exactly
//! this for the wayland xml protocols.
//!
//! Since every structure in this namespace only retrieves the information parsed
//! by the `parser` in a convenient way, it does not copy any value, therefore,
//! the `parser` need to be alive until every initialized structure is deinitialized

const std = @import("std");
const parser = @import("parser.zig");

pub const Error = error {
    UnexpectedElement,
    InvalidAttribute,
} || std.mem.Allocator.Error;

/// Retrieves the information of a parsed protocol in a simple and
/// convenient way
pub const Protocol = struct {
    pub const Name = 0;
    pub const Summary = 1;

    name: []const u8,
    copyright: ?[]const u8,
    description: ?[]const u8,
    summary: ?[]const u8,
    interfaces: []Interface,

    /// Retrieves the information about the given parsed protocol and
    /// allocates memory to hold the retrieved interfaces, so it is
    /// necessary to call `deinit` to free the memory allocated by
    /// this function
    pub fn init(protocol: *const parser.Element, allocator: std.mem.Allocator) Error!Protocol {
        const name = protocol.attributes[Name].?;
        
        var copyright: ?[]const u8 = null;
        var description: ?[]const u8 = null;
        var summary = protocol.attributes[Summary];
        var interfaces = std.ArrayList(Interface).empty;
        errdefer {
            for (interfaces.items) |*item| item.deinit(allocator);
            interfaces.deinit(allocator);
        }

        for (protocol.contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Copyright)) {
                copyright = content.element.contents[0].string;
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Interface)) {
                try interfaces.append(allocator, try Interface.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Protocol {
            .name = name,
            .copyright = copyright,
            .description = description,
            .summary = summary,
            .interfaces = try interfaces.toOwnedSlice(allocator),
        };
    }

    /// Deinitialize the protocol initialized by `init`, freeing all the
    /// allocated memory
    pub fn deinit(self: *Protocol, allocator: std.mem.Allocator) void {
        for (self.interfaces) |*item| item.deinit(allocator);
        allocator.free(self.interfaces);
    }
};

/// Retrieves the information of a parsed interface in a simple and
/// convenient way
pub const Interface = struct {
    pub const Name = 0;
    pub const Version = 1;
    pub const Summary = 2;

    name: []const u8,
    version: []const u8,
    description: ?[]const u8,
    summary: ?[]const u8,
    requests: []Message,
    events: []Message,
    enums: []Enum,

    /// Retrieves the information about the given parsed interface and
    /// allocates memory to hold the retrieved requests, events and enums,
    /// so it is necessary to call `deinit` to free the memory allocated by
    /// this function
    pub fn init(interface: *const parser.Element, allocator: std.mem.Allocator) Error!Interface {
        const name = interface.attributes[Name].?;
        const version = interface.attributes[Version].?;

        var description: ?[]const u8 = null;
        var summary = interface.attributes[Summary];
        var requests = std.ArrayList(Message).empty;
        errdefer {
            for (requests.items) |*item| item.deinit(allocator);
            requests.deinit(allocator);
        }

        var events = std.ArrayList(Message).empty;
        errdefer {
            for (events.items) |*item| item.deinit(allocator);
            events.deinit(allocator);
        }

        var enums = std.ArrayList(Enum).empty;
        errdefer {
            for (enums.items) |*item| item.deinit(allocator);
            enums.deinit(allocator);
        }

        for (interface.contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Request)) {
                try requests.append(allocator, try Message.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Event)) {
                try events.append(allocator, try Message.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Enum)) {
                try enums.append(allocator, try Enum.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Interface {
            .name = name,
            .version = version,
            .description = description,
            .summary = summary,
            .requests = try requests.toOwnedSlice(allocator),
            .events = try events.toOwnedSlice(allocator),
            .enums = try enums.toOwnedSlice(allocator),
        };
    }

    /// Deinitialize the interface initialized by `init`, freeing all the
    /// allocated memory
    pub fn deinit(self: *Interface, allocator: std.mem.Allocator) void {
        for (self.enums) |*item| item.deinit(allocator);
        allocator.free(self.enums);

        for (self.events) |*item| item.deinit(allocator);
        allocator.free(self.events);

        for (self.requests) |*item| item.deinit(allocator);
        allocator.free(self.requests);
    }
};

/// Retrieves the information of a parsed message(request or event) in
/// a simple and convenient way
pub const Message = struct {
    pub const Name = 0;
    pub const Type = 1;
    pub const Since = 2;
    pub const DeprecatedSince = 3;
    pub const Summary = 4;

    name: []const u8,
    type: ?[]const u8,
    since: ?[]const u8,
    deprecatedSince: ?[]const u8,
    description: ?[]const u8,
    summary: ?[]const u8,
    arguments: []Argument,

    /// Retrieves the information about the given parsed message(request or event)
    /// and allocates memory to hold the retrieved arguments, so it is necessary
    /// to call `deinit` to free the memory allocated by this function
    pub fn init(request: *const parser.Element, allocator: std.mem.Allocator) Error!Message {
        const name = request.attributes[Name].?;
        const @"type" = request.attributes[Type];
        const since = request.attributes[Since];
        const deprecatedSince = request.attributes[DeprecatedSince];

        var description: ?[]const u8 = null;
        var summary = request.attributes[Summary];
        var arguments = std.ArrayList(Argument).empty;
        errdefer {
            for (arguments.items) |*item| item.deinit(allocator);
            arguments.deinit(allocator);
        }

        for (request.contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Argument)) {
                try arguments.append(allocator, try Argument.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Message {
            .name = name,
            .type = @"type",
            .since = since,
            .deprecatedSince = deprecatedSince,
            .description = description,
            .summary = summary,
            .arguments = try arguments.toOwnedSlice(allocator),
        };
    }

    /// Deinitialize the message initialized by `init`, freeing all the
    /// allocated memory
    pub fn deinit(self: *Message, allocator: std.mem.Allocator) void {
        for (self.arguments) |*item| item.deinit(allocator);
        allocator.free(self.arguments);
    }
};

/// Retrieves the information of a parsed enum in a simple and
/// convenient way
pub const Enum = struct {
    pub const Name = 0;
    pub const Since = 1;
    pub const Bitfield = 2;
    pub const Summary = 3;

    name: []const u8,
    since: ?[]const u8,
    bitfield: bool,
    description: ?[]const u8,
    summary: ?[]const u8,
    entries: []Entry,

    /// Retrieves the information about the given parsed enum and
    /// allocates memory to hold the retrieved entries, so it is necessary
    /// to call `deinit` to free the memory allocated by this function
    pub fn init(@"enum": *const parser.Element, allocator: std.mem.Allocator) Error!Enum {
        const name = @"enum".attributes[Name].?;
        const since = @"enum".attributes[Since];
        const bitfield = bitfield: {
            const bitfield = @"enum".attributes[Bitfield] orelse break :bitfield false;
            if (std.mem.eql(u8, bitfield, "true")) break :bitfield true;
            if (std.mem.eql(u8, bitfield, "false")) break :bitfield false;
            return Error.InvalidAttribute;
        };

        var description: ?[]const u8 = null;
        var summary = @"enum".attributes[Summary];
        var entries = std.ArrayList(Entry).empty;
        errdefer {
            for (entries.items) |*item| item.deinit(allocator);
            entries.deinit(allocator);
        }

        for (@"enum".contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Entry)) {
                try entries.append(allocator, try Entry.init(&content.element, allocator));
            } else if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Enum {
            .name = name,
            .since = since,
            .bitfield = bitfield,
            .description = description,
            .summary = summary,
            .entries = try entries.toOwnedSlice(allocator),
        };
    }

    /// Deinitialize the enum initialized by `init`, freeing all the
    /// allocated memory
    pub fn deinit(self: *Enum, allocator: std.mem.Allocator) void {
        for (self.entries) |*item| item.deinit(allocator);
        allocator.free(self.entries);
    }
};

/// Retrieves the information of a parsed argument in a simple and
/// convenient way
pub const Argument = struct {
    pub const Specifier = union(enum) {
        interface: []const u8,
        @"enum": []const u8,
    };

    pub const Name = 0;
    pub const Type = 1;
    pub const Interface = 2;
    pub const Enum = 3;
    pub const Summary = 4;
    pub const AllowNull = 5;

    name: []const u8,
    type: []const u8,
    specifier: ?Specifier,
    allowNull: bool,
    description: ?[]const u8,
    summary: ?[]const u8,

    /// Retrieves the information about the given parsed argument and,
    /// since it copies everything from the parser, it does not
    /// allocates memory and does not need any deinitialization,
    /// however, it is a good practice to call `deinit`
    pub fn init(argument: *const parser.Element, allocator: std.mem.Allocator) Error!Argument {
        _ = allocator;

        const name = argument.attributes[Name].?;
        const @"type" = argument.attributes[Type].?;
        const specifier: ?Specifier = specifier: {
            const interface = argument.attributes[Argument.Interface];
            const @"enum" = argument.attributes[Argument.Enum];
            if (interface != null and @"enum" != null) return Error.InvalidAttribute;

            if (interface) |v| break :specifier Specifier { .interface = v };
            if (@"enum") |v| break :specifier Specifier { .@"enum" = v };
            break :specifier null;
        };

        const allowNull = allowNull: {
            const allowNull = argument.attributes[AllowNull] orelse break :allowNull false;
            if (std.mem.eql(u8, allowNull, "true")) break :allowNull true;
            if (std.mem.eql(u8, allowNull, "false")) break :allowNull false;
            return Error.InvalidAttribute;
        };

        var description: ?[]const u8 = null;
        var summary = argument.attributes[Summary];

        for (argument.contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Argument {
            .name = name,
            .type = @"type",
            .specifier = specifier,
            .allowNull = allowNull,
            .description = description,
            .summary = summary,
        };
    }

    /// Deinitialize the argument initialized by `init`, but, since
    /// everything is copied from the parser, there's nothing to 
    /// deinitialize, so this is a noop, however, it is a good practice
    /// to call it anyways
    pub fn deinit(self: *Argument, allocator: std.mem.Allocator) void {
        _ = .{ self, allocator };
    }
};

/// Retrieves the information of a parsed entry in a simple and
/// convenient way
pub const Entry = struct {
    pub const Name = 0;
    pub const Value = 1;
    pub const Summary = 2;
    pub const Since = 3;
    pub const DeprecatedSince = 4;

    name: []const u8,
    value: []const u8,
    since: ?[]const u8,
    deprecatedSince: ?[]const u8,
    description: ?[]const u8,
    summary: ?[]const u8,

    /// Retrieves the information about the given parsed entry and,
    /// since it copies everything from the parser, it does not
    /// allocates memory and does not need any deinitialization,
    /// however, it is a good practice to call `deinit`
    pub fn init(entry: *const parser.Element, allocator: std.mem.Allocator) Error!Entry {
        _ = allocator;

        const name = entry.attributes[Name].?;
        const value = entry.attributes[Value].?;
        const since = entry.attributes[Since];
        const deprecatedSince = entry.attributes[DeprecatedSince];

        var description: ?[]const u8 = null;
        var summary = entry.attributes[Summary];

        for (entry.contents) |content| {
            if (std.mem.eql(u8, content.element.tag, parser.Tags.Description)) {
                try Description.handle(&content.element, &summary, &description);
            } else return Error.UnexpectedElement;
        }

        return Entry {
            .name = name,
            .value = value,
            .since = since,
            .deprecatedSince = deprecatedSince,
            .description = description,
            .summary = summary,
        };
    }

    /// Deinitialize the entry initialized by `init`, but, since
    /// everything is copied from the parser, there's nothing to 
    /// deinitialize, so this is a noop, however, it is a good practice
    /// to call it anyways
    pub fn deinit(self: *Entry, allocator: std.mem.Allocator) void {
        _ = .{ self, allocator };
    }
};

/// Retrieves the information of a parsed description in a simple
/// and convenient way
pub const Description = struct {
    pub const Summary = 0;

    /// This function retrieves the description and summary of a parsed
    /// description element, and since it copies everything from the parser,
    /// there's no need for deinitialization of the retrieved values
    pub fn handle(element: *const parser.Element, summary: *?[]const u8, description: *?[]const u8) !void {
        if (summary.* == null) summary.* = element.attributes[Summary];

        if (element.contents.len == 0) return;
        description.* = element.contents[0].string;
    }
};
