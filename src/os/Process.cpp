#include <hyprutils/os/Process.hpp>
#include <hyprutils/memory/Casts.hpp>
#include <hyprutils/os/FileDescriptor.hpp>
using namespace Hyprutils::OS;
using namespace Hyprutils::Memory;

#include <csignal>
#include <cstdio>
#include <unistd.h>
#include <cstring>
#include <array>
#include <thread>

#include <sys/fcntl.h>
#include <sys/wait.h>
#include <sys/poll.h>

struct Hyprutils::OS::CProcess::impl {
    std::string                                      binary, out, err;
    std::vector<std::string>                         args;
    std::vector<std::pair<std::string, std::string>> env;
    pid_t                                            grandchildPid = 0;
    int                                              stdoutFD = -1, stderrFD = -1, exitCode = 0, stdinFD = -1;
};

static void killAndReap(pid_t pid) {
    kill(pid, SIGKILL);
    waitpid(pid, nullptr, 0);
}

Hyprutils::OS::CProcess::CProcess(const std::string& binary, const std::vector<std::string>& args) : m_impl(new impl()) {
    m_impl->binary = binary;
    m_impl->args   = args;
}

Hyprutils::OS::CProcess::~CProcess() {
    delete m_impl;
}

void Hyprutils::OS::CProcess::addEnv(const std::string& name, const std::string& value) {
    m_impl->env.emplace_back(std::make_pair<>(name, value));
}

bool Hyprutils::OS::CProcess::runSync() {
    int outPipe[2], errPipe[2];
    if (pipe(outPipe))
        return false;
    if (pipe(errPipe)) {
        close(outPipe[0]);
        close(outPipe[1]);
        return false;
    }

    int pid = fork();
    if (pid == -1) {
        close(outPipe[0]);
        close(outPipe[1]);
        close(errPipe[0]);
        close(errPipe[1]);
        return false;
    }

    if (!pid) {
        // child
        close(outPipe[0]);
        close(errPipe[0]);

        dup2(outPipe[1], 1 /* stdout */);
        dup2(errPipe[1], 2 /* stderr */);

        // build argv
        std::vector<char*> argsC;
        argsC.emplace_back(strdup(m_impl->binary.c_str()));
        for (auto& arg : m_impl->args) {
            // Arguments are duplicated for execvp; if execvp fails, they must be freed.
            argsC.emplace_back(strdup(arg.c_str()));
        }

        argsC.emplace_back(nullptr);

        // pass env
        for (auto& [n, v] : m_impl->env) {
            setenv(n.c_str(), v.c_str(), 1);
        }

        execvp(m_impl->binary.c_str(), argsC.data());
        for (auto ptr : argsC) {
            if (ptr)
                free(ptr);
        }
        _exit(1);

    } else {
        // parent
        close(outPipe[1]);
        close(errPipe[1]);

        CFileDescriptor outFD{outPipe[0]}, errFD{errPipe[0]};

        m_impl->out = "";
        m_impl->err = "";

        m_impl->grandchildPid = pid;

        std::array<char, 1024> buf;
        buf.fill(0);

        // wait for read
        ssize_t ret = 0;

        int     fdFlags = fcntl(outFD.get(), F_GETFL, 0);
        if (fcntl(outFD.get(), F_SETFL, fdFlags | O_NONBLOCK) < 0) {
            killAndReap(pid);
            return false;
        }
        fdFlags = fcntl(errFD.get(), F_GETFL, 0);
        if (fcntl(errFD.get(), F_SETFL, fdFlags | O_NONBLOCK) < 0) {
            killAndReap(pid);
            return false;
        }

        pollfd pollfds[2] = {
            {.fd = outFD.get(), .events = POLLIN, .revents = 0},
            {.fd = errFD.get(), .events = POLLIN, .revents = 0},
        };

        while (1337) {
            int ret = poll(pollfds, 2, 5000);

            if (ret < 0) {
                if (errno == EINTR)
                    continue;

                killAndReap(pid);
                return false;
            }

            bool hupd = false;

            for (size_t i = 0; i < 2; ++i) {
                if (pollfds[i].revents & POLLHUP) {
                    hupd = true;
                    break;
                }
            }

            if (hupd)
                break;

            if (pollfds[0].revents & POLLIN) {
                while ((ret = read(outFD.get(), buf.data(), 1023)) > 0) {
                    m_impl->out += std::string_view{buf.data(), sc<size_t>(ret)};
                }

                buf.fill(0);
            }

            if (pollfds[1].revents & POLLIN) {
                while ((ret = read(errFD.get(), buf.data(), 1023)) > 0) {
                    m_impl->err += std::string_view{buf.data(), sc<size_t>(ret)};
                }

                buf.fill(0);
            }
        }

        // Final reads. Nonblock, so its ok.
        while ((ret = read(outFD.get(), buf.data(), 1023)) > 0) {
            m_impl->out += std::string_view{buf.data(), sc<size_t>(ret)};
        }

        buf.fill(0);

        while ((ret = read(errFD.get(), buf.data(), 1023)) > 0) {
            m_impl->err += std::string_view{buf.data(), sc<size_t>(ret)};
        }

        buf.fill(0);

        outFD.reset();
        errFD.reset();

        // reap child
        int status = 0;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status))
            m_impl->exitCode = WEXITSTATUS(status);

        return true;
    }

    return true;
}

bool Hyprutils::OS::CProcess::runAsync() {
    int socket[2];
    if (pipe(socket) != 0)
        return false;

    pid_t child, grandchild;
    child = fork();
    if (child < 0) {
        close(socket[0]);
        close(socket[1]);
        return false;
    }

    if (child == 0) {
        // run in child
        sigset_t set;
        sigemptyset(&set);
        sigprocmask(SIG_SETMASK, &set, nullptr);

        grandchild = fork();
        if (grandchild < 0) {
            // parent will read nothing and fail
            close(socket[0]);
            close(socket[1]);
            _exit(1);
        }

        if (grandchild == 0) {
            // run in grandchild
            close(socket[0]);
            close(socket[1]);
            // build argv
            std::vector<char*> argsC;
            argsC.emplace_back(strdup(m_impl->binary.c_str()));
            for (auto& arg : m_impl->args) {
                argsC.emplace_back(strdup(arg.c_str()));
            }

            argsC.emplace_back(nullptr);

            // pass env
            for (auto& [n, v] : m_impl->env) {
                setenv(n.c_str(), v.c_str(), 1);
            }

            if (m_impl->stdinFD != -1) {
                dup2(m_impl->stdinFD, STDIN_FILENO);
                close(m_impl->stdinFD);
            }
            if (m_impl->stdoutFD != -1) {
                dup2(m_impl->stdoutFD, STDOUT_FILENO);
                close(m_impl->stdoutFD);
            }
            if (m_impl->stderrFD != -1) {
                dup2(m_impl->stderrFD, STDERR_FILENO);
                close(m_impl->stderrFD);
            }

            execvp(m_impl->binary.c_str(), argsC.data());

            for (auto ptr : argsC) {
                if (ptr)
                    free(ptr);
            }

            _exit(1);
        }
        close(socket[0]);
        if (write(socket[1], &grandchild, sizeof(grandchild)) != sizeof(grandchild)) {
            close(socket[1]);
            _exit(1);
        }
        close(socket[1]);
        _exit(0);
    }

    // run in parent
    close(socket[1]);
    ssize_t bytesRead = read(socket[0], &grandchild, sizeof(grandchild));
    close(socket[0]);

    if (bytesRead != sizeof(grandchild)) {
        waitpid(child, nullptr, 0);
        return false;
    }

    // clear child and leave grandchild to init
    waitpid(child, nullptr, 0);

    m_impl->grandchildPid = grandchild;

    return true;
}

const std::string& Hyprutils::OS::CProcess::stdOut() {
    return m_impl->out;
}

const std::string& Hyprutils::OS::CProcess::stdErr() {
    return m_impl->err;
}

pid_t Hyprutils::OS::CProcess::pid() {
    return m_impl->grandchildPid;
}

int Hyprutils::OS::CProcess::exitCode() {
    return m_impl->exitCode;
}

void Hyprutils::OS::CProcess::setStdinFD(int fd) {
    m_impl->stdinFD = fd;
}

void Hyprutils::OS::CProcess::setStdoutFD(int fd) {
    m_impl->stdoutFD = fd;
}

void Hyprutils::OS::CProcess::setStderrFD(int fd) {
    m_impl->stderrFD = fd;
}
