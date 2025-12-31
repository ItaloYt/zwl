//! The parser is needed to parse the informations retrieved
//! by `zxml`, because it does not parse, it just matches the
//! xml structures, so we need to validate the xml and identify
//! each tag and structure present in the xml
//!
//! To parse an xml element you call `parse`

const std = @import("std");
const zxml = @import("zxml");

pub const Error = error {
    MalformedElement,
    AttributeNotFound,
    UnexpectedContent,
    ReferenceNotFound,
    NotImplemented,
} || std.mem.Allocator.Error || zxml.UnicodeError;

/// These are the tags found in wayland xml protocols and
/// are used to parse these files
pub const Tags = struct {
    pub const Protocol = "protocol";
    pub const Copyright = "copyright";
    pub const Interface = "interface";
    pub const Request = "request";
    pub const Event = "event";
    pub const Enum = "enum";
    pub const Argument = "arg";
    pub const Entry = "entry";
    pub const Description = "description";
};

/// This structure represents the `protocol` tag in the xml
/// and it matches the `name` and `summary` attributes and
/// the `description`, `copyright` and `interface` child
/// elements
pub const Protocol = Contents.Element {
    .tag = Tags.Protocol,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "summary", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
            Copyright,
            Interface,
        },
    },
};

/// This structure represents the `copyright` tag in the xml
/// and it only matches the contents(which it expects to be
/// text-only) comprehended between its start tag and end tag
pub const Copyright = Contents.Element {
    .tag = Tags.Copyright,
    .attributes = &.{},
    .content = .{
        .string = true,
    },
};

/// This structure represents the `interface` tag in the xml
/// and it matches the `name`, `version` and `summary` attributes
/// and the `description`, `request`, `event` and `enum` child
/// elements
pub const Interface = Contents.Element {
    .tag = Tags.Interface,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "version" },
        .{ .name = "summary", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
            Request,
            EmptyRequest,
            Event,
            EmptyEvent,
            Enum,
            EmptyEnum,
        },
    },
};

/// This structure represents the `request` tag in the xml
/// and it matches the `name`, `type`, `since`, `deprecated-since`
/// and `summary` attributes and the `description` and `arg` child
/// elements
pub const Request = Contents.Element {
    .tag = Tags.Request,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "type", .optional = true },
        .{ .name = "since", .optional = true },
        .{ .name = "deprecated-since", .optional = true },
        .{ .name = "summary", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
            Argument,
            EmptyArgument,
        },
    },
};

/// This structure represents the `request` tag in the xml
/// and it matches the `name`, `type`, `since`, `deprecated-since`
/// and `summary` attributes, but for an empty request(one that
/// does not have any arguments nor a description)
pub const EmptyRequest = Contents.Element {
    .tag = Tags.Request,
    .attributes = Request.attributes,
    .content = null,
};

/// This structure represents the `event` tag in the xml
/// and it matches the `name`, `type`, `since`, `deprecated-since`
/// and `summary` attributes and the `description` and `arg` child
/// elements
pub const Event = Contents.Element {
    .tag = Tags.Event,
    .attributes = Request.attributes,
    .content = Request.content,
};

/// This structure represents the `event` tag in the xml
/// and it matches the `name`, `type`, `since`, `deprecated-since`
/// and `summary` attributes, but for an empty event(one that
/// does not have any arguments nor a description)
pub const EmptyEvent = Contents.Element {
    .tag = Tags.Event,
    .attributes = Event.attributes,
    .content = null,
};

/// This structure represents the `enum` tag in the xml
/// and it matches the `name`, `since`, `bitfield` and
/// `summary` attributes and the `description` and `entry`
/// child elements
pub const Enum = Contents.Element {
    .tag = Tags.Enum,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "since", .optional = true },
        .{ .name = "bitfield", .optional = true },
        .{ .name = "summary", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
            Entry,
            EmptyEntry,
        }
    }
};

/// This structure represents the `enum` tag in the xml
/// and it matches the `name`, `since`, `bitfield` and
/// `summary` attributes, but for an empty enum(one that
/// does not have any entries nor a description)
pub const EmptyEnum = Contents.Element {
    .tag = Tags.Enum,
    .attributes = Enum.attributes,
    .content = null,
};

/// This structure represents the `arg` tag in the xml
/// and it matches the `name`, `type`, `interface`, `enum`,
/// `summary` and `allow-null` attributes and the `description`
/// child element
pub const Argument = Contents.Element {
    .tag = Tags.Argument,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "type" },
        .{ .name = "interface", .optional = true },
        .{ .name = "enum", .optional = true },
        .{ .name = "summary", .optional = true },
        .{ .name = "allow-null", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
        }
    },
};

/// This structure represents the `arg` tag in the xml
/// and it matches the `name`, `type`, `interface`, `enum`,
/// `summary` and `allow-null` attributes, but for an empty
/// argument(one that does not have a description)
pub const EmptyArgument = Contents.Element {
    .tag = Tags.Argument,
    .attributes = Argument.attributes,
    .content = null,
};

/// This structure represents the `entry` tag in the xml
/// and it matches the `name`, `value`, `summary`, `since`
/// and `deprecated-since` attributes and the `description`
/// child element
pub const Entry = Contents.Element {
    .tag = Tags.Entry,
    .attributes = &.{
        .{ .name = "name" },
        .{ .name = "value" },
        .{ .name = "summary", .optional = true },
        .{ .name = "since", .optional = true },
        .{ .name = "deprecated-since", .optional = true },
    },
    .content = .{
        .elements = &.{
            Description,
            Summary,
        }
    },
};

/// This structure represents the `entry` tag in the xml
/// and it matches the `name`, `value`, `summary` and `since`
/// attributes, but for an empty entry(one that does not have
/// a description)
pub const EmptyEntry = Contents.Element {
    .tag = Tags.Entry,
    .attributes = Entry.attributes,
    .content = null,
};

/// This structure represents the `description` tag in the xml
/// and it matches the `summary` attribute and the contents(which
/// it expects to be text-only) comprehended between its start tag
/// and end tag 
pub const Description = Contents.Element {
    .tag = Tags.Description,
    .attributes = &.{
        .{ .name = "summary", .optional = true },
    },
    .content = .{
        .string = true,
    },
};

/// This structure represents the `description` tag in the xml
/// and it matches the `summary` attribute, but for an empty
/// description(one that does not have any content)
pub const Summary = Contents.Element {
    .tag = Tags.Description,
    .attributes = Description.attributes,
    .content = null,
};

/// Describes an expected attribute, which may be
/// optional or not
pub const Attribute = struct {
    name: []const u8,
    optional: bool = false,
};

/// Describes an expected content, which may be an
/// element or a text
pub const Contents = struct {
    pub const Element = struct {
        tag: []const u8 = "",
        attributes: []const Attribute = &.{},
        content: ?Contents = null, // null means the element has to be empty
    };

    string: ?bool = null, // null means to ignore, false means to throw an error if present, true means to accept if present
    elements: ?[]const Contents.Element = &.{}, // null means to ignore, a slice with length 0 means to throw an error if present, and any other slice means to accept if present.
};

/// If a content is matched, this structure is 
/// created to hold its value and to deinitialize
/// it later
pub const Content = union(enum) {
    string: []u8,
    element: Element,

    pub fn deinit(self: *Content, allocator: std.mem.Allocator) void {
        switch (self.*) {
            .string => |str| allocator.free(str),
            .element => |*e| e.deinit(allocator),
        }
    }
};

/// When an element is matched, this structure is
/// returned and contains the tag that matched,
/// the attributes found and its contents
pub const Element = struct {
    tag: []const u8,

    /// The attributes in that list are in the same order
    /// (and, therefore, both lists have the same length)
    /// specified by the `Contents.Element` structure, so
    /// you can safely access it by using an index
    attributes: []const ?[]const u8,
    contents: []Content,

    pub fn deinit(self: *Element, allocator: std.mem.Allocator) void {
        for (self.contents) |*content| content.deinit(allocator);
        allocator.free(self.contents);

        for (self.attributes) |att| if (att) |v| allocator.free(v);
        allocator.free(self.attributes);
    }
};

/// Represents an entity reference(&<entity>;) and its value as
/// a string
pub const Reference = struct {
    name: []const u8,
    value: []const u8,
};

/// Slice containing all the supported references, the 
/// user may add other unimplemented references by appending
/// the `base_references` as in the following example:
///
/// ```zig
/// const scanner = @import("wayland").scanner;
/// 
/// pub fn main() void {
///     scanner.parser.references = scanner.parser.base_references ++ [_]scanner.parser.Reference {
///         .{ .name = "myref", "value" },
///         ...
///     };
/// }
/// ```
pub const base_references: []const Reference = &.{
    .{ .name = "amp", .value = "&" },
    .{ .name = "lt", .value = "<" },
    .{ .name = "gt", .value = ">" },
};

pub var references: []const Reference = base_references;

/// Given an element matched by `zmxl`, it parses it accordingly to
/// whats expected in the `expect` argument
pub fn parse(element: *zxml.Element, allocator: std.mem.Allocator, comptime expect: Contents.Element) Error!Element {
    if (expect.content) |_| return parseElement(element, allocator, expect)
    else return parseEmpty(element, allocator, expect);
}

fn parseElement(element: *zxml.Element, allocator: std.mem.Allocator, comptime expect: Contents.Element) Error!Element {
    if (element.* != .element) return Error.MalformedElement;

    const e = &element.element;
    const content = expect.content.?;
    
    // Verify if the element is valid by checking if the start and end tag match the right value
    if (!try compareUnicoded(allocator, e.start.name.name.items, expect.tag)) return Error.MalformedElement;
    if (!try compareUnicoded(allocator, e.end.name.name.items, expect.tag)) return Error.MalformedElement;

    // The attribute list has a fixed-size, so we allocate a slice instead
    // of an `ArrayList`
    var atts = try allocator.alloc(?[]const u8, expect.attributes.len);
    @memset(atts, null);
    errdefer {
        for (atts) |att| if (att) |v| allocator.free(v);
        allocator.free(atts);
    }

    var contents = std.ArrayList(Content).empty;
    errdefer {
        for (contents.items) |*item| item.deinit(allocator);
        contents.deinit(allocator);
    }

    // We search for all the existing attributes and
    // retrieve them in the attribute list if it was
    // described in `expected`
    att: for (e.start.attributes.items) |att| {
        for (expect.attributes, 0..) |attb, i| {
            if (try compareUnicoded(allocator, att.name.name.items, attb.name)) {
                atts[i] = try attValueToUtf8(allocator, att.value.content);
                continue :att;
            }
        }

        var str = try zxml.UnicodeUTF8.encode(att.name.name.items, allocator);
        defer str.deinit(allocator);

        std.log.warn("strange attribute in {s}: {s}", .{ expect.tag, str.items });
    }

    // Quick check to verify if an attribute that wasn't optional wasn't found
    for (expect.attributes, 0..) |att, i| if (!att.optional and atts[i] == null) return Error.AttributeNotFound;

    // Iterate over the matched elements and add what's
    // expected to the content list
    for (e.content.content.items) |*el| switch (el.*) {
        .comment => continue,
        .data => |data| {
            if (content.string) |v| { if (!v) return Error.UnexpectedContent; }
            else continue;

            var str = try zxml.UnicodeUTF8.encode(data.content.items, allocator);
            defer str.deinit(allocator);

            try appendLast(&contents, allocator, str.items);
        },
        .reference => |ref| {
            if (content.string) |v| { if (!v) return Error.UnexpectedContent; }
            else continue;

            switch (ref) {
                .entity => |entity| {
                    var name = try zxml.UnicodeUTF8.encode(entity.name.name.items, allocator);
                    defer name.deinit(allocator);

                    const value = value: {
                        for (references) |r| if (std.mem.eql(u8, r.name, name.items)) break :value r.value;
                        return Error.ReferenceNotFound;
                    };

                    try appendLast(&contents, allocator, value);
                },
                .char => return Error.NotImplemented,
            }
        },
        .element => |*e2| {
            if (content.elements == null) continue;
            if (content.elements.?.len == 0) return Error.MalformedElement;

            var value = element: {
                // Check if the current element is expected, if it is, add
                // it to the content list
                inline for (content.elements.?) |ex| if (parse(e2, allocator, ex)) |v| break :element v else |_| {};

                switch (e2.*) {
                    .element => |*e3| {
                        var str = try zxml.UnicodeUTF8.encode(e3.start.name.name.items, allocator);
                        defer str.deinit(allocator);

                        std.debug.print("Strange element inside {s}: {s}\n", .{ expect.tag, str.items });
                    },
                    .empty => |*e3| {
                        var str = try zxml.UnicodeUTF8.encode(e3.name.name.items, allocator);
                        defer str.deinit(allocator);

                        std.debug.print("Strange element inside {s}: {s}\n", .{ expect.tag, str.items });
                    }
                }

                continue;
            };
            errdefer value.deinit(allocator);

            try contents.append(allocator, Content { .element = value });
        },
        else => return Error.UnexpectedContent,
    };

    return Element {
        .tag = expect.tag,
        .attributes = atts,
        .contents = try contents.toOwnedSlice(allocator),
    };
}

fn parseEmpty(element: *zxml.Element, allocator: std.mem.Allocator, comptime expect: Contents.Element) Error!Element {
    if (element.* != .empty) return Error.MalformedElement;

    const e = &element.empty;

    // Verify if the element is valid by checking if its tag is the right one
    if (!try compareUnicoded(allocator, e.name.name.items, expect.tag)) return Error.MalformedElement;

    // The attribute list has a fixed-size, so we allocate a slice instead
    // of an `ArrayList`
    var atts = try allocator.alloc(?[]const u8, expect.attributes.len);
    @memset(atts, null);
    errdefer {
        for (atts) |att| if (att) |v| allocator.free(v);
        allocator.free(atts);
    }

    // We search for all the existing attributes and
    // retrieve them in the attribute list if it was
    // described in `expected`
    att: for (e.attributes.items) |att| {
        for (expect.attributes, 0..) |attb, i| {
            if (try compareUnicoded(allocator, att.name.name.items, attb.name)) {
                atts[i] = try attValueToUtf8(allocator, att.value.content);
                continue :att;
            }
        }

        var str = try zxml.UnicodeUTF8.encode(att.name.name.items, allocator);
        defer str.deinit(allocator);

        std.debug.print("Strange attribute in {s}: {s}\n", .{ expect.tag, str.items });
    }

    // Quick check to verify if an attribute that wasn't optional wasn't found
    for (expect.attributes, 0..) |att, i| if (!att.optional and atts[i] == null) return Error.AttributeNotFound;

    return Element {
        .tag = expect.tag,
        .attributes = atts,
        .contents = try allocator.alloc(Content, 0),
    };
}

/// A convenient way to check if two strings(one in utf-32 and the other one in utf-8)
/// are equal. Useful to compare between values(such as tags names, attributes names, etc.)
/// matched by `zxml` and utf-8 strings
fn compareUnicoded(allocator: std.mem.Allocator, a: []const u21, b: []const u8) Error!bool {
    var text = try zxml.UnicodeUTF8.decode(b, allocator);
    defer text.deinit(allocator);

    return std.mem.eql(u21, a, text.items);
}

/// Useful to parse an attribute value into utf-8
fn attValueToUtf8(allocator: std.mem.Allocator, value: @FieldType(zxml.AttValue, "content")) Error![]const u8 {
    var text = std.ArrayList(u8).empty;
    errdefer text.deinit(allocator);

    for (value.items) |item| {
        switch (item) {
            .string => |string| {
                var str = try zxml.UnicodeUTF8.encode(string.items, allocator);
                defer str.deinit(allocator);

                try text.appendSlice(allocator, str.items);
            },
            .reference => |ref| {
                switch (ref) {
                    .entity => |entity| {
                        var name = try zxml.UnicodeUTF8.encode(entity.name.name.items, allocator);
                        defer name.deinit(allocator);

                        const val = value: {
                            for (references) |r| if (std.mem.eql(u8, r.name, name.items)) break :value r.value;
                            return Error.ReferenceNotFound;
                        };

                        try text.appendSlice(allocator, val);
                    },
                    .char => return Error.NotImplemented,
                }
            }
        }
    }

    return try text.toOwnedSlice(allocator);
}

/// Useful for concatenating consecutive strings or adding new strings
fn appendLast(contents: *std.ArrayList(Content), allocator: std.mem.Allocator, value: []const u8) Error!void {
    if (contents.getLastOrNull()) |last| switch (last) {
        .string => |str| {
            contents.items[contents.items.len - 1].string = try std.mem.concat(allocator, u8, &.{ str, value });
            allocator.free(str);
            return;
        },
        else => {},
    };

    const str = try allocator.dupe(u8, value);
    errdefer allocator.free(str);

    try contents.append(allocator, Content { .string = str });
}
