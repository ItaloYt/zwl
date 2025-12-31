#include "file.h"

const mode_t RWALL = S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP | S_IROTH | S_IWOTH;

static fd_socket_connect_status_t fd_socket_connect_address(fd_t fd, const struct sockaddr *address, socklen_t size);
static fd_socket_bind_status_t fd_socket_bind(fd_t fd, const struct sockaddr *address, socklen_t size);
static fd_socket_accept_status_t fd_socket_accept(fd_t fd, struct sockaddr *address, socklen_t *address_size, fd_t *client);
static fd_socket_receive_status_t fd_socket_receive_from(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, struct sockaddr *address, socklen_t *addr_size, size_t *count);
static fd_socket_receive_status_t fd_socket_receive_fds(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, struct sockaddr *address, socklen_t *address_size, size_t *count, size_t *fd_count);
static fd_socket_send_status_t fd_socket_send_to(fd_t fd, const void *buffer, size_t size, const struct sockaddr *address, socklen_t address_size);
static fd_socket_send_status_t fd_socket_send_fds(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const struct sockaddr *address, socklen_t address_size);

fd_open_status_t fd_open(fd_t *fd, const char *path, fd_open_mode_t mode, fd_open_flag_t flag) {
    switch (mode) {
        case FD_OPEN_MODE_READ_ONLY:
        case FD_OPEN_MODE_WRITE_ONLY:
        case FD_OPEN_MODE_READ_WRITE:
            break;

        default: return FD_OPEN_STATUS_INVALID_MODE;
    }

    switch (flag) {
        case FD_OPEN_FLAG_NONE:
        case FD_OPEN_FLAG_APPEND:
        case FD_OPEN_FLAG_TRUNCATE:
        case FD_OPEN_FLAG_CREATE:
        case FD_OPEN_FLAG_FORCED_CREATE:
        case FD_OPEN_FLAG_APPEND_CREATE:
        case FD_OPEN_FLAG_TRUNCATE_CREATE:
            break;

        default: return FD_OPEN_STATUS_INVALID_FLAG;
    }

    if (fd == NULL) return FD_OPEN_STATUS_INVALID_FD;

    *fd = open(path, mode | flag | O_NONBLOCK | O_CLOEXEC, RWALL);
    if (*fd == -1) switch (errno) {
        case EACCES:
        case EPERM:
        case EROFS: return FD_OPEN_STATUS_PERMISSION_DENIED;
        case EDQUOT:
        case EMFILE:
        case ENFILE:
        case ENOSPC: return FD_OPEN_STATUS_OUT_OF_STORAGE;
        case EBUSY: 
        case EEXIST:
        case ETXTBSY: return FD_OPEN_STATUS_EXISTS;
        case EFAULT:
        case ENAMETOOLONG: return FD_OPEN_STATUS_INVALID_PATH;
        case EFBIG:
        case EINTR: return FD_OPEN_STATUS_INTERRUPTED;
        case EINVAL: return FD_OPEN_STATUS_INVALID_FLAG;
        case EISDIR: return FD_OPEN_STATUS_IS_DIRECTORY;
        case ELOOP: return FD_OPEN_STATUS_IS_SYMBOLIC_LINK;
        case ENODEV:
        case ENXIO: return FD_OPEN_STATUS_SYSTEM_ERROR;
        case ENOENT:
        case ENOTDIR: return FD_OPEN_STATUS_NOT_FOUND;
        case ENOMEM:
        case EOVERFLOW: return FD_OPEN_STATUS_OUT_OF_MEMORY;
        case EOPNOTSUPP: return FD_OPEN_STATUS_NOT_SUPPORTED;
        case EWOULDBLOCK: return FD_OPEN_STATUS_WOULD_BLOCK;
        default: return FD_OPEN_STATUS_ERROR;
    }

    return FD_OPEN_STATUS_SUCCESS;
}

fd_open_status_t fd_shm_open(fd_t *fd, const char *name, fd_open_mode_t mode, fd_open_flag_t flag) {
    switch (mode) {
        case FD_OPEN_MODE_READ_ONLY:
        case FD_OPEN_MODE_READ_WRITE:
            break;

        default: return FD_OPEN_STATUS_INVALID_MODE;
    }

    switch (flag) {
        case FD_OPEN_FLAG_NONE:
        case FD_OPEN_FLAG_CREATE:
        case FD_OPEN_FLAG_FORCED_CREATE:
            break;

        default: return FD_OPEN_STATUS_INVALID_FLAG;
    }

    if (fd == NULL) return FD_OPEN_STATUS_INVALID_FD;

    *fd = shm_open(name, mode | flag, RWALL);
    if (*fd == -1) switch (errno) {
        case EACCES: return FD_OPEN_STATUS_PERMISSION_DENIED;
        case EEXIST: return FD_OPEN_STATUS_EXISTS;
        case EINVAL:
        case ENAMETOOLONG: return FD_OPEN_STATUS_INVALID_PATH;
        case EMFILE:
        case ENFILE: return FD_OPEN_STATUS_OUT_OF_STORAGE;
        case ENOENT: return FD_OPEN_STATUS_NOT_FOUND;
        default: return FD_OPEN_STATUS_ERROR;
    }

    (void) shm_unlink(name);

    return FD_OPEN_STATUS_SUCCESS;
}

fd_socket_open_status_t fd_socket_open(fd_t *fd, fd_socket_domain_t domain, fd_socket_type_t type) {
    switch (domain) {
        case FD_SOCKET_DOMAIN_IPV4:
        case FD_SOCKET_DOMAIN_IPV6:
        case FD_SOCKET_DOMAIN_UNIX:
        case FD_SOCKET_DOMAIN_UNSPECIFIED:
            break;

        default: return FD_SOCKET_OPEN_STATUS_INVALID_DOMAIN;
    }

    switch (type) {
        case FD_SOCKET_TYPE_DATAGRAM:
        case FD_SOCKET_TYPE_RAW:
        case FD_SOCKET_TYPE_SEQUENCED_PACKET:
        case FD_SOCKET_TYPE_STREAM:
            break;
        
        default: return FD_SOCKET_OPEN_STATUS_INVALID_TYPE;
    }

    *fd = socket(domain, type | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (*fd == -1) switch (errno) {
        case EACCES: return FD_SOCKET_OPEN_STATUS_PERMISSION_DENIED;
        case EAFNOSUPPORT: return FD_SOCKET_OPEN_STATUS_UNSUPPORTED_DOMAIN;
        case EINVAL:
        case EPROTONOSUPPORT: return FD_SOCKET_OPEN_STATUS_UNSUPPORTED_TYPE;
        case EMFILE:
        case ENFILE: return FD_SOCKET_OPEN_STATUS_OUT_OF_STORAGE;
        case ENOBUFS:
        case ENOMEM: return FD_SOCKET_OPEN_STATUS_OUT_OF_MEMORY;
        default: return FD_SOCKET_OPEN_STATUS_ERROR;
    }

    return FD_SOCKET_OPEN_STATUS_SUCCESS;
}

fd_socket_connect_status_t fd_socket_connect_ipv4(fd_t fd, const fd_socket_address_ipv4_t *address) {
    if (address == NULL) return FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS;

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(address->port),
        .sin_addr.s_addr = address->address,
    };

    return fd_socket_connect_address(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_connect_status_t fd_socket_connect_ipv6(fd_t fd, const fd_socket_address_ipv6_t *address) {
    if (address == NULL) return FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS;

    struct sockaddr_in6 addr = {
        .sin6_family = AF_INET6,
        .sin6_port = htons(address->port),
        .sin6_flowinfo = address->flow_info,
        .sin6_scope_id = address->scope_id,
    };

    (void) memcpy(&addr.sin6_addr, address->address, sizeof(address->address));

    return fd_socket_connect_address(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_connect_status_t fd_socket_connect_unix(fd_t fd, const fd_socket_address_unix_t *address) {
    struct sockaddr_un addr = {
        .sun_family = AF_UNIX,
    };
    
    const size_t max_length = sizeof(addr.sun_path) / sizeof(char);
    const size_t length = strlen(address->name);
    if (length + 1 > max_length) return FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS;
    (void) memcpy(addr.sun_path, address->name, length + 1);

    return fd_socket_connect_address(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_bind_status_t fd_socket_bind_ipv4(fd_t fd, const fd_socket_address_ipv4_t *address) {
    if (address == NULL) return FD_SOCKET_BIND_STATUS_INVALID_ADDRESS;

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(address->port),
        .sin_addr.s_addr = address->address,
    };

    return fd_socket_bind(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_bind_status_t fd_socket_bind_ipv6(fd_t fd, const fd_socket_address_ipv6_t *address) {
    if (address == NULL) return FD_SOCKET_BIND_STATUS_INVALID_ADDRESS;

    struct sockaddr_in6 addr = {
        .sin6_family = AF_INET6,
        .sin6_port = htons(address->port),
        .sin6_flowinfo = address->flow_info,
        .sin6_scope_id = address->scope_id,
    };

    (void) memcpy(&addr.sin6_addr, address->address, sizeof(address->address));

    return fd_socket_bind(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_bind_status_t fd_socket_bind_unix(fd_t fd, const fd_socket_address_unix_t *address) {
    if (address == NULL) return FD_SOCKET_BIND_STATUS_INVALID_ADDRESS;

    struct sockaddr_un addr = {
        .sun_family = AF_UNIX,
    };

    const size_t max_length = sizeof(addr.sun_path) / sizeof(char);
    const size_t length = strlen(address->name);
    if (length + 1 > max_length) return FD_SOCKET_BIND_STATUS_INVALID_ADDRESS;
    (void) memcpy(addr.sun_path, address->name, length + 1);

    return fd_socket_bind(fd, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_listen_status_t fd_socket_listen(fd_t fd) {
    if (listen(fd, SOMAXCONN) == -1) switch (errno) {
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_LISTEN_STATUS_INVALID_FD;
        case EDESTADDRREQ: return FD_SOCKET_LISTEN_STATUS_NO_ADDRESS;
        case EINVAL: return FD_SOCKET_LISTEN_STATUS_ALREADY_CONNECTED;
        case EOPNOTSUPP: return FD_SOCKET_LISTEN_STATUS_NOT_SUPPORTED;
        case EACCES: return FD_SOCKET_LISTEN_STATUS_PERMISSION_DENIED;
        case ENOBUFS: return FD_SOCKET_LISTEN_STATUS_OUT_OF_MEMORY;
        default: return FD_SOCKET_LISTEN_STATUS_ERROR;
    }

    return FD_SOCKET_LISTEN_STATUS_SUCCESS;
}

fd_socket_accept_status_t fd_socket_accept_ipv4(fd_t fd, fd_socket_address_ipv4_t *address, fd_t *client) {
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_accept_status_t status = fd_socket_accept(fd, (struct sockaddr *) &addr, &addr_size, client);
    if (status != FD_SOCKET_ACCEPT_STATUS_SUCCESS) return status;

    if (address != NULL) {
        address->address = addr.sin_addr.s_addr;
        address->port = ntohs(addr.sin_port);
    }

    return FD_SOCKET_ACCEPT_STATUS_SUCCESS;
}

fd_socket_accept_status_t fd_socket_accept_ipv6(fd_t fd, fd_socket_address_ipv6_t *address, fd_t *client) {
    struct sockaddr_in6 addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_accept_status_t status = fd_socket_accept(fd, (struct sockaddr *) &addr, &addr_size, client);
    if (status != FD_SOCKET_ACCEPT_STATUS_SUCCESS) return status;

    if (address != NULL) {
        (void) memcpy(address->address, &addr.sin6_addr, sizeof(address->address));
        address->port = ntohs(addr.sin6_port);
        address->flow_info = addr.sin6_flowinfo;
        address->scope_id = addr.sin6_scope_id;
    }

    return FD_SOCKET_ACCEPT_STATUS_SUCCESS;
}

fd_socket_accept_status_t fd_socket_accept_unix(fd_t fd, fd_socket_address_unix_t *address, fd_t *client) {
    struct sockaddr_un addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_accept_status_t status = fd_socket_accept(fd, (struct sockaddr *) &addr, &addr_size, client);
    if (status != FD_SOCKET_ACCEPT_STATUS_SUCCESS) return status;

    if (address != NULL && address->name != NULL) {
        const size_t addr_length = strlen(addr.sun_path);
        const size_t min = (addr_length < address->length ? addr_length : address->length);
        (void) memcpy(address->name, addr.sun_path, min * sizeof(char));
        address->name[min + 1] = 0;
    }

    return FD_SOCKET_ACCEPT_STATUS_SUCCESS;
}

fd_read_status_t fd_read(fd_t fd, void *buffer, size_t size, size_t *count) {
    size_t size_read = read(fd, buffer, size);
    if (size_read == -1) switch (errno) {
        case EAGAIN: return FD_READ_STATUS_WOULD_BLOCK;
        case EBADF:
        case EINVAL: return FD_READ_STATUS_INVALID_FD;
        case EFAULT: return FD_READ_STATUS_INVALID_BUFFER;
        case EINTR: return FD_READ_STATUS_INTERRUPTED;
        case EIO: return FD_READ_STATUS_IO_ERROR;
        case EISDIR: return FD_READ_STATUS_IS_DIRECTORY;
        default: return FD_READ_STATUS_ERROR;
    }

    if (count != NULL) *count = size_read;

    return FD_READ_STATUS_SUCCESS;
}

fd_write_status_t fd_write(fd_t fd, const void *buffer, size_t size, size_t *count) {
    size_t size_read = write(fd, buffer, size);
    if (size_read == -1) switch (errno) {
        case EAGAIN: return FD_WRITE_STATUS_WOULD_BLOCK;
        case EBADF:
        case EINVAL: return FD_WRITE_STATUS_INVALID_FD;
        case EDESTADDRREQ:
        case EPIPE: return FD_WRITE_STATUS_UNCONNECTED;
        case EDQUOT:
        case ENOSPC: return FD_WRITE_STATUS_OUT_OF_STORAGE;
        case EFAULT: return FD_WRITE_STATUS_INVALID_BUFFER;
        case EFBIG: return FD_WRITE_STATUS_OUT_OF_MEMORY;
        case EINTR: return FD_WRITE_STATUS_INTERRUPTED;
        case EIO: return FD_WRITE_STATUS_IO_ERROR;
        case EPERM: return FD_WRITE_STATUS_PERMISSION_DENIED;
        default: return FD_WRITE_STATUS_ERROR;
    }

    if (count != NULL) *count = size_read;

    return FD_WRITE_STATUS_SUCCESS;
}

fd_seek_status_t fd_seek(fd_t fd, int offset, fd_seek_whence_t whence, int *off) {
    switch (whence) {
        case FD_SEEK_WHENCE_START:
        case FD_SEEK_WHENCE_CURRENT:
        case FD_SEEK_WHENCE_END:
            break;

        default: return FD_SEEK_STATUS_INVALID_WHENCE;
    }

    size_t new_off = lseek(fd, offset, whence);
    if (new_off == -1) switch (errno) {
        case EBADF:
        case ESPIPE: return FD_SEEK_STATUS_INVALID_FD;
        case EINVAL:
        case ENXIO: return FD_SEEK_STATUS_INVALID_OFFSET;
        case EOVERFLOW: return FD_SEEK_STATUS_OUT_OF_MEMORY;
    }

    if (off != NULL) *off = new_off;

    return FD_SEEK_STATUS_SUCCESS;
}

fd_truncate_status_t fd_truncate(fd_t fd, int size) {
    if (ftruncate(fd, size) == -1) switch (errno) {
        case EINTR: return FD_TRUNCATE_STATUS_INTERRUPTED;
        case EINVAL:
        case EFBIG: return FD_TRUNCATE_STATUS_INVALID_SIZE;
        case EIO: return FD_TRUNCATE_STATUS_IO_ERROR;
        case EBADF: return FD_TRUNCATE_STATUS_INVALID_FD;
        default: return FD_TRUNCATE_STATUS_ERROR;
    }

    return FD_TRUNCATE_STATUS_SUCCESS;
}

fd_map_status_t fd_map(fd_t fd, size_t size, off_t offset, fd_map_mode_t mode, fd_map_flag_t flag, void **ptr) {
    switch (mode) {
        case FD_MAP_MODE_READ_ONLY:
        case FD_MAP_MODE_WRITE_ONLY:
        case FD_MAP_MODE_READ_WRITE:
            break;

        default: return FD_MAP_STATUS_INVALID_MODE;
    }

    switch (flag) {
        case FD_MAP_FLAG_SHARED:
        case FD_MAP_FLAG_PRIVATE:
            break;

        default: return FD_MAP_STATUS_INVALID_FLAG;
    }

    void *mapped = mmap(NULL, size, mode, flag, fd, offset);
    if (mapped == NULL) switch (errno) {
        case EACCES:
        case EPERM:
        case ETXTBSY: return FD_MAP_STATUS_PERMISSION_DENIED;
        case EAGAIN: return FD_MAP_STATUS_WOULD_BLOCK;
        case EBADF: return FD_MAP_STATUS_INVALID_FD;
        case EEXIST: return FD_MAP_STATUS_ALREADY_EXISTS;
        case EINVAL: return FD_MAP_STATUS_INVALID_MAPPING;
        case ENFILE: return FD_MAP_STATUS_OUT_OF_STORAGE;
        case ENODEV: return FD_MAP_STATUS_NOT_SUPPORTED;
        case ENOMEM:
        case EOVERFLOW: return FD_MAP_STATUS_OUT_OF_MEMORY;
        default: return FD_MAP_STATUS_ERROR;
    }

    if (ptr != NULL) *ptr = mapped;

    return FD_MAP_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, size_t *count) {
    switch (mode) {
        case FD_SOCKET_RECEIVE_MODE_READ:
        case FD_SOCKET_RECEIVE_MODE_PEEK:
        case FD_SOCKET_RECEIVE_MODE_READ_ALL:
        case FD_SOCKET_RECEIVE_MODE_PEEK_ALL:
            break;

        default: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
    }

reading:
    size_t size_read = recv(fd, buffer, size, mode);
    if (size_read == -1) switch (errno) {
        case EAGAIN: {
            if (mode != FD_SOCKET_RECEIVE_MODE_READ_ALL && mode != FD_SOCKET_RECEIVE_MODE_PEEK_ALL)
                return FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK;

            goto reading;
        }
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_RECEIVE_STATUS_INVALID_FD;
        case ECONNRESET: return FD_SOCKET_RECEIVE_STATUS_CONNECTION_CLOSED;
        case EINTR: return FD_SOCKET_RECEIVE_STATUS_INTERRUPTED;
        case EINVAL:
        case EOPNOTSUPP: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
        case ENOTCONN: return FD_SOCKET_RECEIVE_STATUS_UNCONNECTED;
        case ETIMEDOUT: return FD_SOCKET_RECEIVE_STATUS_TIMED_OUT;
        case EIO: return FD_SOCKET_RECEIVE_STATUS_IO_ERROR;
        case ENOBUFS:
        case ENOMEM: return FD_SOCKET_RECEIVE_STATUS_OUT_OF_MEMORY;
        default: return FD_SOCKET_RECEIVE_STATUS_ERROR;
    }
    if (size_read == 0) return FD_SOCKET_RECEIVE_STATUS_SHUTDOWN;

    if (count != NULL) *count = size_read;

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_from_ipv4(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_ipv4_t *address, size_t *count) {
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_from(fd, buffer, size, mode, (struct sockaddr *) &addr, &addr_size, count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL) {
        address->address = addr.sin_addr.s_addr;
        address->port = ntohs(addr.sin_port);
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_from_ipv6(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_ipv6_t *address, size_t *count) {
    struct sockaddr_in6 addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_from(fd, buffer, size, mode, (struct sockaddr *) &addr, &addr_size, count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL) {
        (void) memcpy(address->address, &addr.sin6_addr, sizeof(address->address));
        address->flow_info = addr.sin6_flowinfo;
        address->scope_id = addr.sin6_scope_id;
        address->port = ntohs(addr.sin6_port);
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_from_unix(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, fd_socket_address_unix_t *address, size_t *count) {
    struct sockaddr_un addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_from(fd, buffer, size, mode, (struct sockaddr *) &addr, &addr_size, count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL && address->name != NULL) {
        const size_t address_length = strlen(addr.sun_path);
        size_t min = (address_length < address->length ? address_length : address->length);
        (void) memcpy(address->name, addr.sun_path, min * sizeof(char));
        address->name[min + 1] = 0;
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_fds_ipv4(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_ipv4_t *address, size_t *count, size_t *fd_count) {
    struct sockaddr_in addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_fds(fd, buffer, size, fds, length, mode, (struct sockaddr *) &addr, &addr_size, count, fd_count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL) {
        address->address = addr.sin_addr.s_addr;
        address->port = ntohs(address->port);
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_fds_ipv6(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_ipv6_t *address, size_t *count, size_t *fd_count) {
    struct sockaddr_in6 addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_fds(fd, buffer, size, fds, length, mode, (struct sockaddr *) &addr, &addr_size, count, fd_count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL) {
        (void) memcpy(address->address, &addr.sin6_addr, sizeof(address->address));
        address->flow_info = addr.sin6_flowinfo;
        address->scope_id = addr.sin6_scope_id;
        address->port = ntohs(address->port);
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_receive_status_t fd_socket_receive_fds_unix(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, fd_socket_address_unix_t *address, size_t *count, size_t *fd_count) {
    struct sockaddr_un addr;
    socklen_t addr_size = sizeof(addr);

    fd_socket_receive_status_t status = fd_socket_receive_fds(fd, buffer, size, fds, length, mode, (struct sockaddr *) &addr, &addr_size, count, fd_count);
    if (status != FD_SOCKET_RECEIVE_STATUS_SUCCESS) return status;

    if (address != NULL && address->name != NULL) {
        const size_t addr_length = strlen(addr.sun_path);
        const size_t min = (addr_length < address->length ? addr_length : address->length);
        (void) memcpy(address->name, addr.sun_path, min * sizeof(char));
        address->name[min + 1] = 0;
    }

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

fd_socket_send_status_t fd_socket_send(fd_t fd, const void *buffer, size_t size) {
    size_t offset = 0;
    while (offset < size) {
        size_t send_size = send(fd, buffer + offset, size - offset, 0);
        if (send_size == -1) switch (errno) {
            case EAGAIN: return FD_SOCKET_SEND_STATUS_WOULD_BLOCK;
            case EBADF:
            case ENOTSOCK: return FD_SOCKET_SEND_STATUS_INVALID_FD;
            case ECONNRESET: return FD_SOCKET_SEND_STATUS_CONNECTION_CLOSED;
            case EDESTADDRREQ:
            case ENOTCONN:
            case EPIPE: return FD_SOCKET_SEND_STATUS_UNCONNECTED;
            case EINTR: return FD_SOCKET_SEND_STATUS_INTERRUPTED;
            case EMSGSIZE:
            case ENOBUFS: return FD_SOCKET_SEND_STATUS_OUT_OF_MEMORY;
            case EOPNOTSUPP: return FD_SOCKET_SEND_STATUS_NOT_SUPPORTED;
            case EACCES: return FD_SOCKET_SEND_STATUS_PERMISSION_DENIED;
            case EIO: return FD_SOCKET_SEND_STATUS_IO_ERROR;
            case ENETDOWN:
            case ENETUNREACH: return FD_SOCKET_SEND_STATUS_UNREACHABLE;
            default: return FD_SOCKET_SEND_STATUS_ERROR;
        }

        offset += send_size;
    }

    return FD_SOCKET_SEND_STATUS_SUCCESS;
}

fd_socket_send_status_t fd_socket_send_to_ipv4(fd_t fd, const void *buffer, size_t size, const fd_socket_address_ipv4_t *address) {
    if (address == NULL) return fd_socket_send_to(fd, buffer, size, NULL, 0);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(address->port),
        .sin_addr.s_addr = address->address,
    };

    return fd_socket_send_to(fd, buffer, size, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_send_status_t fd_socket_send_to_ipv6(fd_t fd, const void *buffer, size_t size, const fd_socket_address_ipv6_t *address) {
    if (address == NULL) return fd_socket_send_to(fd, buffer, size, NULL, 0);

    struct sockaddr_in6 addr = {
        .sin6_family = AF_INET6,
        .sin6_port = htons(address->port),
        .sin6_flowinfo = address->flow_info,
        .sin6_scope_id = address->scope_id,
    };

    (void) memcpy(&addr.sin6_addr, address->address, sizeof(address->address));

    return fd_socket_send_to(fd, buffer, size, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_send_status_t fd_socket_send_to_unix(fd_t fd, const void *buffer, size_t size, const fd_socket_address_unix_t *address) {
    if (address == NULL) return fd_socket_send_to(fd, buffer, size, NULL, 0);

    struct sockaddr_un addr = {
        .sun_family = AF_UNIX,
    };
    
    const size_t max_length = sizeof(addr.sun_path) / sizeof(char);
    const size_t length = strlen(address->name);
    if (length + 1 > max_length) return FD_SOCKET_SEND_STATUS_INVALID_ADDRESS;
    (void) memcpy(addr.sun_path, address, length + 1);

    return fd_socket_send_to(fd, buffer, size, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_send_status_t fd_socket_send_fds_ipv4(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_ipv4_t *address) {
    if (address == NULL) return fd_socket_send_fds(fd, buffer, size, fds, length, NULL, 0);

    struct sockaddr_in addr = {
        .sin_family = AF_INET,
        .sin_port = htons(address->port),
        .sin_addr.s_addr = address->address,
    };

    return fd_socket_send_fds(fd, buffer, size, fds, length, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_send_status_t fd_socket_send_fds_ipv6(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_ipv6_t *address) {
    if (address == NULL) return fd_socket_send_fds(fd, buffer, size, fds, length, NULL, 0);

    struct sockaddr_in6 addr = {
        .sin6_family = AF_INET6,
        .sin6_port = htons(address->port),
        .sin6_flowinfo = address->flow_info,
        .sin6_scope_id = address->scope_id,
    };

    (void) memcpy(&addr.sin6_addr, address->address, sizeof(address->address));

    return fd_socket_send_fds(fd, buffer, size, fds, length, (const struct sockaddr *) &addr, sizeof(addr));
}

fd_socket_send_status_t fd_socket_send_fds_unix(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const fd_socket_address_unix_t *address) {
    if (address == NULL) return fd_socket_send_fds(fd, buffer, size, fds, length, NULL, 0);

    struct sockaddr_un addr = {
        .sun_family = AF_UNIX,
    };

    const size_t max_length = sizeof(addr.sun_path) / sizeof(char);
    const size_t address_length = strlen(address->name);
    if (length + 1 > max_length) return FD_SOCKET_SEND_STATUS_INVALID_ADDRESS;
    (void) memcpy(addr.sun_path, address, address_length + 1);

    return fd_socket_send_fds(fd, buffer, size, fds, length, (const struct sockaddr *) &addr, sizeof(addr));
}

void fd_unmap(void *ptr, size_t size) {
    (void) munmap(ptr, size);
}

void fd_shutdown(fd_t fd) {
    (void) shutdown(fd, SHUT_RDWR);
}

void fd_close(fd_t fd) {
    (void) close(fd);
}

static fd_socket_send_status_t fd_socket_send_fds(fd_t fd, const void *buffer, size_t size, const fd_t *fds, size_t length, const struct sockaddr *address, socklen_t address_size) {
    size_t offset = 0;
    size_t fd_offset = 0;

    while (offset < size) {
        char buf[CMSG_ALIGN(CMSG_SPACE((length - fd_offset) * sizeof(fd_t)))];

        struct msghdr message = {
            .msg_name = (void *) address,
            .msg_namelen = address_size,
            .msg_iov = (struct iovec[]) {
                (struct iovec) {
                    .iov_base = (void *) buffer + offset,
                    .iov_len = size - offset,
                },
            },
            .msg_iovlen = 1,
            .msg_control = buf,
            .msg_controllen = sizeof(buf),
            .msg_flags = 0,
        };

        struct cmsghdr *cmsg = CMSG_FIRSTHDR(&message);
        cmsg->cmsg_len = CMSG_LEN((length - fd_offset) * sizeof(fd_t));
        cmsg->cmsg_level = SOL_SOCKET;
        cmsg->cmsg_type = SCM_RIGHTS;

        (void) memcpy(CMSG_DATA(cmsg), fds + fd_offset, (length - fd_offset) * sizeof(fd_t));

        size_t send_size = sendmsg(fd, &message, 0);
        if (send_size == -1) switch (errno) {
            case EAFNOSUPPORT:
            case ENAMETOOLONG:
            case ENOENT:
            case ENOTDIR:
            case EINVAL: return FD_SOCKET_SEND_STATUS_INVALID_ADDRESS;
            case EAGAIN: return FD_SOCKET_SEND_STATUS_WOULD_BLOCK;
            case EBADF:
            case ENOTSOCK: return FD_SOCKET_SEND_STATUS_INVALID_FD;
            case ECONNRESET: return FD_SOCKET_SEND_STATUS_CONNECTION_CLOSED;
            case EDESTADDRREQ:
            case ENOTCONN:
            case EPIPE: return FD_SOCKET_SEND_STATUS_UNCONNECTED;
            case EINTR: return FD_SOCKET_SEND_STATUS_INTERRUPTED;
            case EMSGSIZE:
            case ENOBUFS: return FD_SOCKET_SEND_STATUS_OUT_OF_MEMORY;
            case EOPNOTSUPP: return FD_SOCKET_SEND_STATUS_NOT_SUPPORTED;
            case EACCES: return FD_SOCKET_SEND_STATUS_PERMISSION_DENIED;
            case EIO: return FD_SOCKET_SEND_STATUS_IO_ERROR;
            case ELOOP: return FD_SOCKET_SEND_STATUS_IS_SYMBOLIC_LINK;
            case EISCONN: return FD_SOCKET_SEND_STATUS_ALREADY_CONNECTED;
            case ENETDOWN:
            case ENETUNREACH:
            case EHOSTUNREACH: return FD_SOCKET_SEND_STATUS_UNREACHABLE;
            default: return FD_SOCKET_SEND_STATUS_ERROR;
        }

        offset += send_size;
    }

    return FD_SOCKET_SEND_STATUS_SUCCESS;
}

static fd_socket_send_status_t fd_socket_send_to(fd_t fd, const void *buffer, size_t size, const struct sockaddr *address, socklen_t address_size) {
    size_t offset = 0;

    while (offset < size) {
        size_t send_size = sendto(fd, buffer + offset, size - offset, 0, address, address_size);
        if (send_size == -1) switch (errno) {
            case EAFNOSUPPORT:
            case ENAMETOOLONG:
            case ENOENT:
            case ENOTDIR:
            case EINVAL: return FD_SOCKET_SEND_STATUS_INVALID_ADDRESS;
            case EAGAIN: return FD_SOCKET_SEND_STATUS_WOULD_BLOCK;
            case EBADF:
            case ENOTSOCK: return FD_SOCKET_SEND_STATUS_INVALID_FD;
            case ECONNRESET: return FD_SOCKET_SEND_STATUS_CONNECTION_CLOSED;
            case EDESTADDRREQ:
            case ENOTCONN:
            case EPIPE: return FD_SOCKET_SEND_STATUS_UNCONNECTED;
            case EINTR: return FD_SOCKET_SEND_STATUS_INTERRUPTED;
            case EMSGSIZE:
            case ENOBUFS: return FD_SOCKET_SEND_STATUS_OUT_OF_MEMORY;
            case EOPNOTSUPP: return FD_SOCKET_SEND_STATUS_NOT_SUPPORTED;
            case EACCES: return FD_SOCKET_SEND_STATUS_PERMISSION_DENIED;
            case EIO: return FD_SOCKET_SEND_STATUS_IO_ERROR;
            case ELOOP: return FD_SOCKET_SEND_STATUS_IS_SYMBOLIC_LINK;
            case EISCONN: return FD_SOCKET_SEND_STATUS_ALREADY_CONNECTED;
            case ENETDOWN:
            case ENETUNREACH:
            case EHOSTUNREACH: return FD_SOCKET_SEND_STATUS_UNREACHABLE;
            default: return FD_SOCKET_SEND_STATUS_ERROR;
        }

        offset += send_size;
    }

    return FD_SOCKET_SEND_STATUS_SUCCESS;
}

static fd_socket_receive_status_t fd_socket_receive_fds(fd_t fd, void *buffer, size_t size, fd_t *fds, size_t length, fd_socket_receive_mode_t mode, struct sockaddr *address, socklen_t *address_size, size_t *count, size_t *fd_count) {
    switch (mode) {
        case FD_SOCKET_RECEIVE_MODE_READ:
        case FD_SOCKET_RECEIVE_MODE_PEEK:
        case FD_SOCKET_RECEIVE_MODE_READ_ALL:
        case FD_SOCKET_RECEIVE_MODE_PEEK_ALL:
            break;

        default: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
    }

    char buf[CMSG_SPACE(length * sizeof(fd_t))];

    struct msghdr message = {
        .msg_name = (void *) address,
        .msg_namelen = (address_size != NULL ? *address_size : 0),
        .msg_iov = (struct iovec[]) {
            (struct iovec) {
                .iov_base = buffer,
                .iov_len = size,
            },
        },
        .msg_iovlen = 1,
        .msg_control = buf,
        .msg_controllen = sizeof(buf),
        .msg_flags = mode,
    };

reading:
    size_t size_read = recvmsg(fd, &message, mode);
    if (size_read == -1) switch (errno) {
        case EAGAIN: {
            if (mode != FD_SOCKET_RECEIVE_MODE_READ_ALL && mode != FD_SOCKET_RECEIVE_MODE_PEEK_ALL)
                return FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK;

            goto reading;
        }
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_RECEIVE_STATUS_INVALID_FD;
        case ECONNRESET: return FD_SOCKET_RECEIVE_STATUS_CONNECTION_CLOSED;
        case EINTR: return FD_SOCKET_RECEIVE_STATUS_INTERRUPTED;
        case EINVAL:
        case EOPNOTSUPP: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
        case ENOTCONN: return FD_SOCKET_RECEIVE_STATUS_UNCONNECTED;
        case ETIMEDOUT: return FD_SOCKET_RECEIVE_STATUS_TIMED_OUT;
        case EIO: return FD_SOCKET_RECEIVE_STATUS_IO_ERROR;
        case ENOBUFS:
        case ENOMEM: return FD_SOCKET_RECEIVE_STATUS_OUT_OF_MEMORY;
        default: return FD_SOCKET_RECEIVE_STATUS_ERROR;
    }
    if (size_read == 0) return FD_SOCKET_RECEIVE_STATUS_SHUTDOWN;
    if (count != NULL) *count = size_read;

    if (fd_count != NULL) *fd_count = 0;

    if (fds != NULL) {
        struct cmsghdr *cmsg = CMSG_FIRSTHDR(&message);
        while (cmsg != NULL && cmsg->cmsg_type != SCM_RIGHTS) cmsg = CMSG_NXTHDR(&message, cmsg);
        if (cmsg == NULL) return FD_SOCKET_RECEIVE_STATUS_SUCCESS;

        const size_t rfd_count = (cmsg->cmsg_len - sizeof(struct cmsghdr)) / sizeof(fd_t);
        const size_t fd_min_count = (rfd_count < length ? rfd_count : length);
        if (fd_count != NULL) *fd_count = fd_min_count;

        (void) memcpy(fds, CMSG_DATA(cmsg), fd_min_count * sizeof(fd_t));
    }

    if (address_size != NULL) *address_size = message.msg_namelen;

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

static fd_socket_receive_status_t fd_socket_receive_from(fd_t fd, void *buffer, size_t size, fd_socket_receive_mode_t mode, struct sockaddr *address, socklen_t *address_size, size_t *count) {
    switch (mode) {
        case FD_SOCKET_RECEIVE_MODE_READ:
        case FD_SOCKET_RECEIVE_MODE_PEEK:
        case FD_SOCKET_RECEIVE_MODE_READ_ALL:
        case FD_SOCKET_RECEIVE_MODE_PEEK_ALL:
            break;

        default: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
    }

reading:
    size_t size_read = recvfrom(fd, buffer, size, mode, address, address_size);
    if (size_read == -1) switch (errno) {
        case EAGAIN: {
            if (mode != FD_SOCKET_RECEIVE_MODE_READ_ALL && mode != FD_SOCKET_RECEIVE_MODE_PEEK_ALL)
                return FD_SOCKET_RECEIVE_STATUS_WOULD_BLOCK;

            goto reading;
        }
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_RECEIVE_STATUS_INVALID_FD;
        case ECONNRESET: return FD_SOCKET_RECEIVE_STATUS_CONNECTION_CLOSED;
        case EINTR: return FD_SOCKET_RECEIVE_STATUS_INTERRUPTED;
        case EINVAL:
        case EOPNOTSUPP: return FD_SOCKET_RECEIVE_STATUS_INVALID_MODE;
        case ENOTCONN: return FD_SOCKET_RECEIVE_STATUS_UNCONNECTED;
        case ETIMEDOUT: return FD_SOCKET_RECEIVE_STATUS_TIMED_OUT;
        case EIO: return FD_SOCKET_RECEIVE_STATUS_IO_ERROR;
        case ENOBUFS:
        case ENOMEM: return FD_SOCKET_RECEIVE_STATUS_OUT_OF_MEMORY;
        default: return FD_SOCKET_RECEIVE_STATUS_ERROR;
    }
    if (size_read == 0) return FD_SOCKET_RECEIVE_STATUS_SHUTDOWN;
    if (count != NULL) *count = size_read;

    return FD_SOCKET_RECEIVE_STATUS_SUCCESS;
}

static fd_socket_accept_status_t fd_socket_accept(fd_t fd, struct sockaddr *address, socklen_t *address_size, fd_t *client) {
    fd_t client_fd = accept(fd, address, address_size);
    if (client_fd == -1) switch(errno) {
        case EAGAIN: return FD_SOCKET_ACCEPT_STATUS_WOULD_BLOCK;
        case EBADF:
        case EINVAL:
        case ENOTSOCK: return FD_SOCKET_ACCEPT_STATUS_INVALID_FD;
        case ECONNABORTED: return FD_SOCKET_ACCEPT_STATUS_ABORTED;
        case EINTR: return FD_SOCKET_ACCEPT_STATUS_INTERRUPTED;
        case EMFILE:
        case ENFILE: return FD_SOCKET_ACCEPT_STATUS_OUT_OF_STORAGE;
        case ENOBUFS:
        case ENOMEM: return FD_SOCKET_ACCEPT_STATUS_OUT_OF_MEMORY;
        case EOPNOTSUPP: return FD_SOCKET_ACCEPT_STATUS_NOT_SUPPORTED;
        case EPROTO: return FD_SOCKET_ACCEPT_STATUS_PROTOCOL_ERROR;
        default: return FD_SOCKET_ACCEPT_STATUS_ERROR;
    }

    if (client != NULL) *client = client_fd;

    return FD_SOCKET_ACCEPT_STATUS_SUCCESS;
}

static fd_socket_bind_status_t fd_socket_bind(fd_t fd, const struct sockaddr *address, socklen_t size) {
    if (bind(fd, address, size) == -1) switch (errno) {
        case EADDRINUSE: return FD_SOCKET_BIND_STATUS_ADDRESS_IN_USE;
        case EADDRNOTAVAIL:
        case EAFNOSUPPORT:
        case EDESTADDRREQ:
        case EISDIR:
        case ENAMETOOLONG:
        case ENOENT:
        case ENOTDIR: return FD_SOCKET_BIND_STATUS_INVALID_ADDRESS;
        case EALREADY:
        case EINPROGRESS: return FD_SOCKET_BIND_STATUS_ALREADY_BINDING;
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_BIND_STATUS_INVALID_FD;
        case EINVAL:
        case EISCONN: return FD_SOCKET_BIND_STATUS_ALREADY_CONNECTED;
        case ENOBUFS: return FD_SOCKET_BIND_STATUS_OUT_OF_MEMORY;
        case EOPNOTSUPP: return FD_SOCKET_BIND_STATUS_NOT_SUPPORTED;
        case EACCES:
        case EROFS: return FD_SOCKET_BIND_STATUS_PERMISSION_DENIED;
        case EIO: return FD_SOCKET_BIND_STATUS_IO_ERROR;
        case ELOOP: return FD_SOCKET_BIND_STATUS_IS_SYMBOLIC_LINK;
        default: return FD_SOCKET_BIND_STATUS_ERROR;
    }

    return FD_SOCKET_BIND_STATUS_SUCCESS;
}

static fd_socket_connect_status_t fd_socket_connect_address(fd_t fd, const struct sockaddr *address, socklen_t size) {
    if (connect(fd, address, size) == -1) switch (errno) {
        case EACCES:
        case EPERM: return FD_SOCKET_CONNECT_STATUS_PERMISSION_DENIED;
        case EADDRINUSE:
        case EADDRNOTAVAIL:
        case EFAULT: return FD_SOCKET_CONNECT_STATUS_INVALID_ADDRESS;
        case EAFNOSUPPORT:
        case EPROTOTYPE: return FD_SOCKET_CONNECT_STATUS_INVALID_DOMAIN;
        case EAGAIN: return FD_SOCKET_CONNECT_STATUS_WOULD_BLOCK;
        case EALREADY:
        case EINPROGRESS: return FD_SOCKET_CONNECT_STATUS_CONNECTING;
        case EBADF:
        case ENOTSOCK: return FD_SOCKET_CONNECT_STATUS_INVALID_FD;
        case ECONNREFUSED: return FD_SOCKET_CONNECT_STATUS_REFUSED;
        case EINTR: return FD_SOCKET_CONNECT_STATUS_INTERRUPTED;
        case EISCONN: return FD_SOCKET_CONNECT_STATUS_ALREADY_CONNECTED;
        case ENETUNREACH: return FD_SOCKET_CONNECT_STATUS_UNREACHABLE;
        case ETIMEDOUT: return FD_SOCKET_CONNECT_STATUS_TIMED_OUT;
        default: return FD_SOCKET_CONNECT_STATUS_ERROR;
    }

    return FD_SOCKET_CONNECT_STATUS_SUCCESS;
}
