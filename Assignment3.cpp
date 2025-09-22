// min_with_fork_and_pipe.cpp
// Compile: g++ -std=gnu++17 -O2 min_with_fork_and_pipe.cpp -o min_min
// Run:     ./min_min
#include <array>
#include <algorithm>
#include <iostream>
#include <random>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>

int main()
{
    // Generate data
    std::array<int, 20> a{};
    std::random_device rd;
    std::mt19937 rng(rd());
    std::uniform_int_distribution<int> dist(0, 999);
    for (auto &x : a)
        x = dist(rng);

    std::cout << "Array: ";
    for (size_t i = 0; i < a.size(); ++i)
    {
        std::cout << a[i] << (i + 1 == a.size() ? '\n' : ' ');
    }

    //create pipe (child -> parent)
    int fds[2];
    if (pipe(fds) == -1)
    {
        perror("pipe");
        return 1;
    }

    // Fork
    pid_t pid = fork();
    if (pid < 0)
    {
        perror("fork");
        return 1;
    }

    if (pid == 0)
    {
        //CHILD: min of a[10..19], send via pipe 
        close(fds[0]); // close read end
        int m2 = a[10];
        for (int i = 11; i < 20; ++i)
            m2 = std::min(m2, a[i]);

        std::cout << "[Child ] PID=" << getpid()
                  << "  min(second half) = " << m2 << std::endl;

        if (write(fds[1], &m2, sizeof(m2)) != sizeof(m2))
        {
            perror("write");
        }
        close(fds[1]);
        _exit(0);
    }
    else
    {
        // 0PARENT: min of a[0..9], read child's min 
        close(fds[1]); // close write end

        int m1 = a[0];
        for (int i = 1; i < 10; ++i)
            m1 = std::min(m1, a[i]);

        int m2 = 0;
        ssize_t got = read(fds[0], &m2, sizeof(m2));
        if (got != sizeof(m2))
        {
            perror("read");
            close(fds[0]);
            int st;
            waitpid(pid, &st, 0);
            return 1;
        }
        close(fds[0]);

        int st = 0;
        waitpid(pid, &st, 0);

        std::cout << "[Parent] PID=" << getpid()
                  << "  min(first half)  = " << m1
                  << "  | received from child PID=" << pid
                  << " value=" << m2 << std::endl;

        std::cout << "Overall minimum = " << std::min(m1, m2) << std::endl;
    }
    return 0;
}
