#ifndef BSM_EXCEPT_H
#define BSM_EXCEPT_H

#include <string>

namespace bsm 
{
    class exception
    {
    protected:
        std::string message;

    public:
        exception() = default;
        exception(const exception& e) = default;
        exception(const std::string& msg) : message(msg) {}
        ~exception() = default;

        const char* what() const noexcept {
            return message.c_str();
        }
    };

} // namespace bsm

#endif // BSM_EXCEPT_H