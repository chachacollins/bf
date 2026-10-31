#include <cstring>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>

#include <fstream>
#include <iostream>
#include <vector>

char *read_file(char *filepath)
{
    int fd = open(filepath, O_RDONLY);
    if (fd < 0) [[unlikely]]
    {
        perror("ERROR: ");
        exit(69);
    }
    struct stat  sb;
    if (fstat(fd, &sb) == -1) [[unlikely]]
    {
        perror("ERROR: ");
        exit(69);
    }
    void *addr = mmap(NULL, sb.st_size, PROT_READ, MAP_PRIVATE,fd, 0);
    if (addr == MAP_FAILED) [[unlikely]]
    {
        perror("MMAP");
        exit(69);
    }
    madvise(addr, sb.st_size, MADV_SEQUENTIAL);
    return (char*)addr;
}

enum CommandKind
{
    LARR = '<',
    RARR = '>',
    PLUS = '+',
    MINUS = '-',
    DOT = '.',
    COMMA = ',',
    LBRACK = '[',
    RBRACK = ']',
};

struct Command
{
    CommandKind kind;
    int value;
};

class Lexer
{
    std::string_view source;
public:
    Lexer(char *src)
    {
        source = src;
    }
    std::vector<Command> get_commands()
    {
        std::vector<Command> commands;
        std::vector<int> addr_stk;
        int idx = 0;
        for(auto c: source)
        {
            switch(c)
            {
                case '+':
                case '-':
                case '<':
                case '>':
                case '.':
                case ':':
                case ',':
                {
                    auto kind = static_cast<CommandKind>(c);
                    Command command = {kind, 1};
                    commands.emplace_back(command);
                    idx++;
                    break;
                }
                case '[':
                {
                    auto kind = static_cast<CommandKind>(c);
                    Command command = {kind, idx};
                    addr_stk.emplace_back(idx);
                    commands.emplace_back(command);
                    idx++;
                    break;
                }
                case ']':
                {
                    int val = addr_stk.back();
                    addr_stk.pop_back();
                    auto kind = static_cast<CommandKind>(c);
                    Command command = {kind, val};
                    commands[val].value = idx;
                    commands.emplace_back(command);
                    idx++;
                    break;
                }
                default:
                    continue;
            }
        }
        if(addr_stk.size() != 0)
            std::cout << "ERROR: there is an unbalanced brace in the program";
        return commands;
    }
};

void print_commands(std::vector<Command>& commands)
{
    for(auto command: commands)
    {
        switch(command.kind)
        {
            case PLUS:
                std::cout << "PLUS\n";
                break;
            case MINUS:
                std::cout << "MINUS\n";
                break;
            case LARR:
                std::cout << "LARR\n";
                break;
            case RARR:
                std::cout << "RARR\n";
                break;
            case DOT:
                std::cout << "DOT\n";
                break;
            case COMMA:
                std::cout << "COMMA\n";
                break;
            case LBRACK:
                std::cout << "LBRACK\n";
                break;
            case RBRACK:
                std::cout << "RBRACK\n";
                break;
            default:
                std::cout << "UNREACHABLE\n";
        }
    }
}

void eval(std::vector<Command> &commands)
{
    size_t dp = 0;
    size_t ip = 0;
    size_t data_size = 1024 * 1024;
    unsigned char *data = (unsigned char *)realloc(NULL, data_size);
    memset(data, 0, data_size);
    while(true)
    {
        if(commands.size() == ip) return;
        auto command = commands[ip];
        switch(command.kind)
        {
            case LARR:
                if(dp < 0)
                {
                    std::cerr << "ERROR: memory underflow\n";
                    exit(1);
                }
                dp -= 1;
                ip++;
                break;
            case RARR:
                if(data_size <= dp)
                {
                    data_size *= 2;
                    data = (unsigned char *)realloc(data, data_size);
                }
                dp += 1;
                ip++;
                break;
            case PLUS:
                data[dp] += 1;
                ip++;
                break;
            case MINUS:
                data[dp] -= 1;
                ip++;
                break;
            case DOT:
                std::cout << data[dp];
                ip++;
                break;
            case COMMA:
                data[dp] = fgetc(stdin);
                ip++;
                break;
            case LBRACK:
                if(data[dp] == 0)
                    ip = command.value + 1;
                else
                    ip++;
                break;
            case RBRACK:
                if(data[dp] != 0)
                    ip = command.value + 1;
                else
                    ip++;
                break;
            default:
                std::cerr << "NOT POSSIBLE\n";
                exit(69);
        }
    }
}

int main(int argc, char** argv)
{
    if(argc < 2)
    {
        std::cerr << "ERROR: please provide a file to interpret\n";
        return 1;
    }
    char *file = read_file(argv[1]);
    Lexer lexer = Lexer(file);
    std::vector<Command> commands = lexer.get_commands();
    eval(commands);
    return 0;
}
