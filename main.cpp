#include "driver/compilerdriver.h"

#include "utils/exceptions/format.h"

int main(int argc, char *argv[])
{

    CompilerDriver driver;

    try 
    {
        driver.run(argc, argv);
    } 
    catch(const bsm::exception& e) 
    { 
        raise_exception(e); 
    }
    catch(const std::exception& e)
    {
        raise_exception(e);
    }

    return 0;
}
