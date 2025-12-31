#pragma once
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/socket.h>
#include <sys/mman.h>
#include <netinet/in.h>
#include <linux/un.h>
#include <arpa/inet.h>
#include <string.h>

typedef int fd_t;

typedef enum {
    FD_OPEN_STATUS_SUCCESS = 0,
    FD_OPEN_STATUS_INVALID_FD,
    FD_OPEN_STATUS_INVALID_PATH,
    FD_OPEN_STATUS_INVALID_MODE,
    FD_OPEN_STATUS_PERMISSION_DENIED,
    FD_OPEN_STATUS_EXISTS,
    FD_OPEN_STATUS_OUT_OF_STORAGE,
    FD_OPEN_STATUS_INTERRUPTED,
    FD_OPEN_STATUS_INVALID_FLAG,
    FD_OPEN_STATUS_IS_DIRECTORY,
    FD_OPEN_STATUS_IS_SYMBOLIC_LINK,
    FD_OPEN_STATUS_SYSTEM_ERROR,
    FD_OPEN_STATUS_NOT_FOUND,
    FD_OPEN_STATUS_OUT_OF_MEMORY,
    FD_OPEN_STATUS_NOT_SUPPORTED,
    FD_OPEN_STATUS_WOULD_BLOCK,
    FD_OPEN_STATUS_ERROR,
} fd_open_status_t;

typedef enum {
    FD_OPEN_MODE_READ_ONLY = O_RDONLY,
    FD_OPEN_MODE_WRITE_ONLY = O_WRONLY,
    FD_OPEN_MODE_READ_WRITE = O_RDWR,
} fd_open_mode_t;

typedef enum {
    FD_OPEN_FLAG_NONE = 0,
    FD_OPEN_FLAG_APPEND = O_APPEND,
    FD_OPEN_FLAG_TRUNCATE = O_TRUNC,
    FD_OPEN_FLAG_CREATE = O_CREAT,
    FD_OPEN_FLAG_FORCED_CREATE = O_CREAT | O_EXCL,
    FD_OPEN_FLAG_APPEND_CREATE = O_APPEND | O_CREAT,
    FD_OPEN_FLAG_TRUNCATE_CREATE = O_TRUNC | O_CREAT,
} fd_open_flag_t;

typedef enum {
    FD_SOCKET_OPEN_STATUS_SUCCESS = 0,
    FD_SOCKET_OPEN_STATUS_INVALID_DOMAIN,
    FD_SOCKET_OPEN_STATUS_INVALID_TYPE,
    FD_SOCKET_OPEN_STATUS_PERMISSION_DENIED,
    FD_SOCKET_OPEN_STATUS_UNSUPPORTED_DOMAIN,
    FD_SOCKET_OPEN_STATUS_UNSUPPORTED_TYPE,
    FD_SOCKET_OPEN_STATUS_OUT_OF_STORAGE,
    FD_SOCKET_OPEN_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_OPEN_STATUS_ERROR,
} fd_socket_open_status_t;

typedef enum {
    FD_SOCKET_DOMAIN_UNIX = AF_UNIX,
    FD_SOCKET_DOMAIN_IPV4 = AF_INET,
    FD_SOCKET_DOMAIN_IPV6 = AF_INET6,
    FD_SOCKET_DOMAIN_UNSPECIFIED = AF_UNSPEC,
} fd_socket_domain_t;

typedef enum {
    FD_SOCKET_TYPE_DATAGRAM = SOCK_DGRAM,
    FD_SOCKET_TYPE_RAW = SOCK_RAW,
    FD_SOCKET_TYPE_SEQUENCED_PACKET = SOCK_SEQPACKET,
    FD_SOCKET_TYPE_STREAM = SOCK_STREAM,
} fd_socket_type_t;

typedef enum {
    FD_SOCKET_CONNECT_STATUS_SUCCESS = 0,
    FD_SOCKET_CONNECT_STATUS_PERMISSION_DENIED,
    FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS,
    FD_SOCKET_CONNECT_STATUS_INVALID_DOMAIN,
    FD_SOCKET_CONNECT_STATUS_WOULD_BLOCK,
    FD_SOCKET_CONNECT_STATUS_CONNECTING,
    FD_SOCKET_CONNECT_STATUS_INVALID_FD,
    FD_SOCKET_CONNECT_STATUS_REFUSED,
    FD_SOCKET_CONNECT_STATUS_INTERRUPTED,
    FD_SOCKET_CONNECT_STATUS_ALREADY_CONNECTED,
    FD_SOCKET_CONNECT_STATUS_UNREACHABLE,
    FD_SOCKET_CONNECT_STATUS_TIMED_OUT,
    FD_SOCKET_CONNECT_STATUS_ERROR,
} fd_socket_connect_status_t;

typedef enum {
    FD_SOCKET_BIND_STATUS_SUCCESS = 0,
    FD_SOCKET_BIND_STATUS_ADDRESS_IN_USE,
    FD_SOCKET_BIND_STATUS_INVALID_ADDRESS,
    FD_SOCKET_BIND_STATUS_ALREADY_BINDING,
    FD_SOCKET_BIND_STATUS_INVALID_FD,
    FD_SOCKET_BIND_STATUS_ALREADY_CONNECTED,
    FD_SOCKET_BIND_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_BIND_STATUS_NOT_SUPPORTED,
    FD_SOCKET_BIND_STATUS_PERMISSION_DENIED,
    FD_SOCKET_BIND_STATUS_IO_ERROR,
    FD_SOCKET_BIND_STATUS_IS_SYMBOLIC_LINK,
    FD_SOCKET_BIND_STATUS_ERROR,
} fd_socket_bind_status_t;

typedef enum {
    FD_SOCKET_LISTEN_STATUS_SUCCESS = 0,
    FD_SOCKET_LISTEN_STATUS_INVALID_FD,
    FD_SOCKET_LISTEN_STATUS_NO_ADDRESS,
    FD_SOCKET_LISTEN_STATUS_ALREADY_CONNECTED,
    FD_SOCKET_LISTEN_STATUS_NOT_SUPPORTED,
    FD_SOCKET_LISTEN_STATUS_PERMISSION_DENIED,
    FD_SOCKET_LISTEN_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_LISTEN_STATUS_ERROR,
} fd_socket_listen_status_t;

typedef enum {
    FD_SOCKET_ACCEPT_STATUS_SUCCESS = 0,
    FD_SOCKET_ACCEPT_STATUS_WOULD_BLOCK,
    FD_SOCKET_ACCEPT_STATUS_INVALID_FD,
    FD_SOCKET_ACCEPT_STATUS_ABORTED,
    FD_SOCKET_ACCEPT_STATUS_INTERRUPTED,
    FD_SOCKET_ACCEPT_STATUS_OUT_OF_STORAGE,
    FD_SOCKET_ACCEPT_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_ACCEPT_STATUS_NOT_SUPPORTED,
    FD_SOCKET_ACCEPT_STATUS_PROTOCOL_ERROR,
    FD_SOCKET_ACCEPT_STATUS_ERROR,
} fd_socket_accept_status_t;

typedef enum {
    FD_READ_STATUS_SUCCESS = 0,
    FD_READ_STATUS_WOULD_BLOCK,
    FD_READ_STATUS_INVALID_FD,
    FD_READ_STATUS_INVALID_BUFFER,
    FD_READ_STATUS_INTERRUPTED,
    FD_READ_STATUS_IO_ERROR,
    FD_READ_STATUS_IS_DIRECTORY,
    FD_READ_STATUS_OUT_OF_MEMORY,
    FD_READ_STATUS_ERROR,
} fd_read_status_t;

typedef enum {
    FD_WRITE_STATUS_SUCCESS = 0,
    FD_WRITE_STATUS_WOULD_BLOCK,
    FD_WRITE_STATUS_INVALID_FD,
    FD_WRITE_STATUS_UNCONNECTED,
    FD_WRITE_STATUS_OUT_OF_STORAGE,
    FD_WRITE_STATUS_INVALID_BUFFER,
    FD_WRITE_STATUS_OUT_OF_MEMORY,
    FD_WRITE_STATUS_INTERRUPTED,
    FD_WRITE_STATUS_IO_ERROR,
    FD_WRITE_STATUS_PERMISSION_DENIED,
    FD_WRITE_STATUS_ERROR,
} fd_write_status_t;

typedef enum {
    FD_SEEK_STATUS_SUCCESS = 0,
    FD_SEEK_STATUS_INVALID_WHENCE,
    FD_SEEK_STATUS_INVALID_FD,
    FD_SEEK_STATUS_INVALID_OFFSET,
    FD_SEEK_STATUS_OUT_OF_MEMORY,
    FD_SEEK_STATUS_ERROR,
} fd_seek_status_t;

typedef enum {
    FD_SEEK_WHENCE_START = SEEK_SET,
    FD_SEEK_WHENCE_CURRENT = SEEK_CUR,
    FD_SEEK_WHENCE_END = SEEK_END,
} fd_seek_whence_t;

typedef enum {
    FD_TRUNCATE_STATUS_SUCCESS = 0,
    FD_TRUNCATE_STATUS_INTERRUPTED,
    FD_TRUNCATE_STATUS_INVALID_SIZE,
    FD_TRUNCATE_STATUS_IO_ERROR,
    FD_TRUNCATE_STATUS_INVALID_FD,
    FD_TRUNCATE_STATUS_ERROR,
} fd_truncate_status_t;

typedef enum {
    FD_MAP_STATUS_SUCCESS = 0,
    FD_MAP_STATUS_INVALID_MODE,
    FD_MAP_STATUS_INVALID_FLAG,
    FD_MAP_STATUS_PERMISSION_DENIED,
    FD_MAP_STATUS_WOULD_BLOCK,
    FD_MAP_STATUS_INVALID_FD,
    FD_MAP_STATUS_ALREADY_EXISTS,
    FD_MAP_STATUS_INVALID_MAPPING,
    FD_MAP_STATUS_OUT_OF_STORAGE,
    FD_MAP_STATUS_NOT_SUPPORTED,
    FD_MAP_STATUS_OUT_OF_MEMORY,
    FD_MAP_STATUS_ERROR,
} fd_map_status_t;

typedef enum {
    FD_MAP_MODE_READ_ONLY = PROT_READ,
    FD_MAP_MODE_WRITE_ONLY = PROT_WRITE,
    FD_MAP_MODE_READ_WRITE = PROT_READ | PROT_WRITE,
} fd_map_mode_t;

typedef enum {
    FD_MAP_FLAG_SHARED = MAP_SHARED,
    FD_MAP_FLAG_PRIVATE = MAP_PRIVATE,
} fd_map_flag_t;

typedef enum {
    FD_SOCKET_RECEIVE_STATUS_SUCCESS = 0,
    FD_SOCKET_RECEIVE_STATUS_INVALID_MODE,
    FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK,
    FD_SOCKET_RECEIVE_STATUS_INVALID_FD,
    FD_SOCKET_RECEIVE_STATUS_CONNECTION_CLOSED,
    FD_SOCKET_RECEIVE_STATUS_INTERRUPTED,
    FD_SOCKET_RECEIVE_STATUS_UNCONNECTED,
    FD_SOCKET_RECEIVE_STATUS_TIMED_OUT,
    FD_SOCKET_RECEIVE_STATUS_IO_ERROR,
    FD_SOCKET_RECEIVE_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_RECEIVE_STATUS_SHUTDOWN,
    FD_SOCKET_RECEIVE_STATUS_ERROR,
} fd_socket_receive_status_t;

typedef enum {
    FD_SOCKET_RECEIVE_MODE_READ = 0,
    FD_SOCKET_RECEIVE_MODE_PEEK = MSG_PEEK,
    FD_SOCKET_RECEIVE_MODE_READ_ALL = MSG_WAITALL,
    FD_SOCKET_RECEIVE_MODE_PEEK_ALL = MSG_PEEK | MSG_WAITALL,
} fd_socket_receive_mode_t;

typedef struct {
    unsigned address;
    unsigned short port;
} fd_socket_address_ipv4_t;

typedef struct {
    unsigned char address[16];
    unsigned flow_info;
    unsigned scope_id;
    unsigned short port;
} fd_socket_address_ipv6_t;

typedef struct {
    char *name;
    size_t length;
} fd_socket_address_unix_t;

typedef enum {
    FD_SOCKET_SEND_STATUS_SUCCESS = 0,
    FD_SOCKET_SEND_STATUS_WOULD_BLOCK,
    FD_SOCKET_SEND_STATUS_INVALID_FD,
    FD_SOCKET_SEND_STATUS_CONNECTION_CLOSED,
    FD_SOCKET_SEND_STATUS_UNCONNECTED,
    FD_SOCKET_SEND_STATUS_INTERRUPTED,
    FD_SOCKET_SEND_STATUS_OUT_OF_MEMORY,
    FD_SOCKET_SEND_STATUS_NOT_SUPPORTED,
    FD_SOCKET_SEND_STATUS_PERMISSION_DENIED,
    FD_SOCKET_SEND_STATUS_IO_ERROR,
    FD_SOCKET_SEND_STATUS_UNREACHABLE,
    FD_SOCKET_SEND_STATUS_INVALID_ADDRESS,
    FD_SOCKET_SEND_STATUS_IS_SYMBOLIC_LINK,
    FD_SOCKET_SEND_STATUS_ALREADY_CONNECTED,
    FD_SOCKET_SEND_STATUS_ERROR,
} fd_socket_send_status_t;

fd_open_status_t fd_open(fd_t *fd, const char *path, fd_open_mode_t mode, fd_open_flag_t flag);
fd_open_status_t fd_shm_open(fd_t *fd, const char *name, fd_open_mode_t mode, fd_open_flag_t flag);
fd_socket_open_status_t fd_socket_open(fd_t *fd, fd_socket_domain_t domain, fd_socket_type_t type);
fd_socket_connect_status_t fd_socket_connect_ipv4(fd_t fd, const fd_socket_address_ipv4_t *address);
fd_socket_connect_status_t fd_socket_connect_ipv6(fd_t fd, const fd_socket_address_ipv6_t *address);
fd_socket_connect_status_t fd_socket_connect_unix(fd_t fd, const fd_socket_address_unix_t *address);
fd_socket_bind_status_t fd_socket_bind_ipv4(fd_t fd, const fd_socket_address_ipv4_t *address);
fd_socket_bind_status_t fd_socket_bind_ipv6(fd_t fd, const fd_socket_address_ipv6_t *address);
fd_socket_bind_status_t fd_socket_bind_unix(fd_t fd, const fd_socket_address_unix_t *address);
fd_socket_listen_status_t fd_socket_listen(fd_t fd);
fd_socket_accept_status_t fd_socket_accept_ipv4(fd_t fd, fd_socket_address_ipv4_t *address, fd_t *client);
fd_socket_accept_status_t fd_socket_accept_ipv6(fd_t fd, fd_socket_address_ipv6_t *address, fd_t *client);
fd_socket_accept_status_t fd_socket_accept_unix(fd_t fd, fd_socket_address_unix_t *address, fd_t *client);

fd_read_status_t fd_read(fd_t fd, void *buffer, size_t size, size_t *count);
fd_write_status_t fd_write(fd_t fd, const void *buffer, size_t size, size_t *count);
fd_seek_status_t fd_seek(fd_t fd, int offset, fd_seek_whence_t whence, int *off);
fd_truncate_status_t fd_truncate(fd_t fd, int size);
fd_map_status_t fd_map(fd_t fd, size_t size, off_t offset, fd_map_mode_t mode, fd_map_flag_t flag, void **ptr);

fd_socket_receive_status_t fd_socket_receive(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, size_t *count);
fd_socket_receive_status_t fd_socket_receive_from_ipv4(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_ipv4_t *address, size_t *count);
fd_socket_receive_status_t fd_socket_receive_from_ipv6(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_ipv6_t *address, size_t *count);
fd_socket_receive_status_t fd_socket_receive_from_unix(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_unix_t *address, size_t *count);
fd_socket_receive_status_t fd_socket_receive_fds_ipv4(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_ipv4_t *address, size_t *count, size_t *fd_count);
fd_socket_receive_status_t fd_socket_receive_fds_ipv6(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_ipv6_t *address, size_t *count, size_t *fd_count);
fd_socket_receive_status_t fd_socket_receive_fds_unix(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_unix_t *address, size_t *count, size_t *fd_count);
fd_socket_send_status_t fd_socket_send(fd_t fd, const void *buffer, size_t size);
fd_socket_send_status_t fd_socket_send_to_ipv4(fd_t fd, const void *buffer, size_t size, const fd_socket_address_ipv4_t *address);
fd_socket_send_status_t fd_socket_send_to_ipv6(fd_t fd, const void *buffer, size_t size, const fd_socket_address_ipv6_t *address);
fd_socket_send_status_t fd_socket_send_to_unix(fd_t fd, const void *buffer, size_t size, const fd_socket_address_unix_t *address);
fd_socket_send_status_t fd_socket_send_fds_ipv4(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_ipv4_t *address);
fd_socket_send_status_t fd_socket_send_fds_ipv6(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_ipv6_t *address);
fd_socket_send_status_t fd_socket_send_fds_unix(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_unix_t *address);

void fd_unmap(void *ptr, size_t size);
void fd_shutdown(fd_t fd);
void fd_close(fd_t fd);

static const char *const fd_open_status_strings[] = {
    [FD_OPEN_STATUS_SUCCESS] = "success",
    [FD_OPEN_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_OPEN_STATUS_INVALID_PATH] = "invalid path",
    [FD_OPEN_STATUS_INVALID_MODE] = "invalid mode",
    [FD_OPEN_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_OPEN_STATUS_EXISTS] = "already exists",
    [FD_OPEN_STATUS_OUT_OF_STORAGE] = "out of storage",
    [FD_OPEN_STATUS_INTERRUPTED] = "interrupted",
    [FD_OPEN_STATUS_INVALID_FLAG] = "invalid flag",
    [FD_OPEN_STATUS_IS_DIRECTORY] = "is directory",
    [FD_OPEN_STATUS_IS_SYMBOLIC_LINK] = "symbolic link loop",
    [FD_OPEN_STATUS_SYSTEM_ERROR] = "system error",
    [FD_OPEN_STATUS_NOT_FOUND] = "file not found",
    [FD_OPEN_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_OPEN_STATUS_WOULD_BLOCK] = "would block",
    [FD_OPEN_STATUS_ERROR] = "error",
};

static const char *const fd_socket_open_status_strings[] = {
    [FD_SOCKET_OPEN_STATUS_SUCCESS] = "success",
    [FD_SOCKET_OPEN_STATUS_INVALID_DOMAIN] = "invalid domain",
    [FD_SOCKET_OPEN_STATUS_INVALID_TYPE] = "invalid type",
    [FD_SOCKET_OPEN_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_SOCKET_OPEN_STATUS_UNSUPPORTED_DOMAIN] = "unsupported domain",
    [FD_SOCKET_OPEN_STATUS_UNSUPPORTED_TYPE] = "unsupported type",
    [FD_SOCKET_OPEN_STATUS_OUT_OF_STORAGE] = "out of storage",
    [FD_SOCKET_OPEN_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_OPEN_STATUS_ERROR] = "error",
};

static const char *const fd_socket_connect_status_strings[] = {
    [FD_SOCKET_CONNECT_STATUS_SUCCESS] = "success",
    [FD_SOCKET_CONNECT_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS] = "invalid address",
    [FD_SOCKET_CONNECT_STATUS_INVALID_DOMAIN] = "invalid domain",
    [FD_SOCKET_CONNECT_STATUS_WOULD_BLOCK] = "would block",
    [FD_SOCKET_CONNECT_STATUS_CONNECTING] = "already connecting",
    [FD_SOCKET_CONNECT_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SOCKET_CONNECT_STATUS_REFUSED] = "connection refused",
    [FD_SOCKET_CONNECT_STATUS_INTERRUPTED] = "interrupted",
    [FD_SOCKET_CONNECT_STATUS_ALREADY_CONNECTED] = "already connected",
    [FD_SOCKET_CONNECT_STATUS_UNREACHABLE] = "unreachable",
    [FD_SOCKET_CONNECT_STATUS_TIMED_OUT] = "timed out",
    [FD_SOCKET_CONNECT_STATUS_ERROR] = "error",
};

static const char *const fd_socket_bind_status_strings[] = {
    [FD_SOCKET_BIND_STATUS_SUCCESS] = "success",
    [FD_SOCKET_BIND_STATUS_ADDRESS_IN_USE] = "address in use",
    [FD_SOCKET_BIND_STATUS_INVALID_ADDRESS] = "invalid address",
    [FD_SOCKET_BIND_STATUS_ALREADY_BINDING] = "already binding",
    [FD_SOCKET_BIND_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SOCKET_BIND_STATUS_ALREADY_CONNECTED] = "already connected",
    [FD_SOCKET_BIND_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_BIND_STATUS_NOT_SUPPORTED] = "not supported",
    [FD_SOCKET_BIND_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_SOCKET_BIND_STATUS_IO_ERROR] = "io error",
    [FD_SOCKET_BIND_STATUS_IS_SYMBOLIC_LINK] = "symbolic link loop",
    [FD_SOCKET_BIND_STATUS_ERROR] = "error",
};

static const char *const fd_socket_listen_status_strings[] = {
    [FD_SOCKET_LISTEN_STATUS_SUCCESS] = "success",
    [FD_SOCKET_LISTEN_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SOCKET_LISTEN_STATUS_NO_ADDRESS] = "no address bound",
    [FD_SOCKET_LISTEN_STATUS_ALREADY_CONNECTED] = "already connected",
    [FD_SOCKET_LISTEN_STATUS_NOT_SUPPORTED] = "not supported",
    [FD_SOCKET_LISTEN_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_SOCKET_LISTEN_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_LISTEN_STATUS_ERROR] = "error",
};

static const char *const fd_socket_accept_status_strings[] = {
    [FD_SOCKET_ACCEPT_STATUS_SUCCESS] = "success",
    [FD_SOCKET_ACCEPT_STATUS_WOULD_BLOCK] = "would block",
    [FD_SOCKET_ACCEPT_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SOCKET_ACCEPT_STATUS_ABORTED] = "aborted",
    [FD_SOCKET_ACCEPT_STATUS_INTERRUPTED] = "interrupted",
    [FD_SOCKET_ACCEPT_STATUS_OUT_OF_STORAGE] = "out of storage",
    [FD_SOCKET_ACCEPT_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_ACCEPT_STATUS_NOT_SUPPORTED] = "not supported",
    [FD_SOCKET_ACCEPT_STATUS_PROTOCOL_ERROR] = "protocol error",
    [FD_SOCKET_ACCEPT_STATUS_ERROR] = "error",
};

static const char *const fd_read_status_strings[] = {
    [FD_READ_STATUS_SUCCESS] = "success",
    [FD_READ_STATUS_WOULD_BLOCK] = "would block",
    [FD_READ_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_READ_STATUS_INVALID_BUFFER] = "invalid buffer",
    [FD_READ_STATUS_INTERRUPTED] = "interrupted",
    [FD_READ_STATUS_IO_ERROR] = "io error",
    [FD_READ_STATUS_IS_DIRECTORY] = "is directory",
    [FD_READ_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_READ_STATUS_ERROR] = "error",
};

static const char *const fd_write_status_strings[] = {
    [FD_WRITE_STATUS_SUCCESS] = "success",
    [FD_WRITE_STATUS_WOULD_BLOCK] = "would block",
    [FD_WRITE_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_WRITE_STATUS_UNCONNECTED] = "unconnected",
    [FD_WRITE_STATUS_OUT_OF_STORAGE] = "out of storage",
    [FD_WRITE_STATUS_INVALID_BUFFER] = "invalid buffer",
    [FD_WRITE_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_WRITE_STATUS_INTERRUPTED] = "interrupted",
    [FD_WRITE_STATUS_IO_ERROR] = "io error",
    [FD_WRITE_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_WRITE_STATUS_ERROR] = "error",
};

static const char *const fd_seek_status_strings[] = {
    [FD_SEEK_STATUS_SUCCESS] = "success",
    [FD_SEEK_STATUS_INVALID_WHENCE] = "invalid whence",
    [FD_SEEK_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SEEK_STATUS_INVALID_OFFSET] = "invalid offset",
    [FD_SEEK_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SEEK_STATUS_ERROR] = "error",
};

static const char *const fd_truncate_status_strings[] = {
    [FD_TRUNCATE_STATUS_SUCCESS] = "success",
    [FD_TRUNCATE_STATUS_INTERRUPTED] = "interrupted",
    [FD_TRUNCATE_STATUS_INVALID_SIZE] = "invalid size",
    [FD_TRUNCATE_STATUS_IO_ERROR] = "io error",
    [FD_TRUNCATE_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_TRUNCATE_STATUS_ERROR] = "error",
};

static const char *const fd_map_status_strings[] = {
    [FD_MAP_STATUS_SUCCESS] = "success",
    [FD_MAP_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_MAP_STATUS_WOULD_BLOCK] = "would block",
    [FD_MAP_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_MAP_STATUS_ALREADY_EXISTS] = "already exists",
    [FD_MAP_STATUS_INVALID_MAPPING] = "invalid mapping",
    [FD_MAP_STATUS_OUT_OF_STORAGE] = "out of storage",
    [FD_MAP_STATUS_NOT_SUPPORTED] = "not supported",
    [FD_MAP_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_MAP_STATUS_ERROR] = "error",
};

static const char *const fd_socket_receive_status_strings[] = {
    [FD_SOCKET_RECEIVE_STATUS_SUCCESS] = "success",
    [FD_SOCKET_RECEIVE_STATUS_INVALID_MODE] = "invalid mode",
    [FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK] = "would block",
    [FD_SOCKET_RECEIVE_STATUS_INVALID_FD] = "invalid file descriptor",
    [FD_SOCKET_RECEIVE_STATUS_CONNECTION_CLOSED] = "connection closed",
    [FD_SOCKET_RECEIVE_STATUS_INTERRUPTED] = "interrupted",
    [FD_SOCKET_RECEIVE_STATUS_UNCONNECTED] = "unconnected",
    [FD_SOCKET_RECEIVE_STATUS_TIMED_OUT] = "timed out",
    [FD_SOCKET_RECEIVE_STATUS_IO_ERROR] = "io error",
    [FD_SOCKET_RECEIVE_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_RECEIVE_STATUS_SHUTDOWN] = "shutdown",
    [FD_SOCKET_RECEIVE_STATUS_ERROR] = "error",
};

static const char *const fd_socket_send_status_strings[] = {
    [FD_SOCKET_SEND_STATUS_SUCCESS] = "success",
    [FD_SOCKET_SEND_STATUS_WOULD_BLOCK] = "would block",
    [FD_SOCKET_SEND_STATUS_CONNECTION_CLOSED] = "connection closed",
    [FD_SOCKET_SEND_STATUS_UNCONNECTED] = "unconnected",
    [FD_SOCKET_SEND_STATUS_INTERRUPTED] = "interrupted",
    [FD_SOCKET_SEND_STATUS_OUT_OF_MEMORY] = "out of memory",
    [FD_SOCKET_SEND_STATUS_NOT_SUPPORTED] = "not supported",
    [FD_SOCKET_SEND_STATUS_PERMISSION_DENIED] = "permission denied",
    [FD_SOCKET_SEND_STATUS_IO_ERROR] = "io error",
    [FD_SOCKET_SEND_STATUS_UNREACHABLE] = "unreachable",
    [FD_SOCKET_SEND_STATUS_INVALID_ADDRESS] = "invalid address",
    [FD_SOCKET_SEND_STATUS_IS_SYMBOLIC_LINK] = "symbolic link loop",
    [FD_SOCKET_SEND_STATUS_ALREADY_CONNECTED] = "already connected",
    [FD_SOCKET_SEND_STATUS_ERROR] = "error",
};
