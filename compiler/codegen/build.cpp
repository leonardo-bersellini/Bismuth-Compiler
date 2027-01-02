#include "codegenerator.h"

#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>

#include <llvm/MC/TargetRegistry.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Host.h>

#include <llvm/IR/Verifier.h>
#include <llvm/IR/LegacyPassManager.h>

#include "utils/ansi/ansi.h"
namespace clr = ansi::color;

#include "linker/linker.h"

/*
 * Questa funzione si occupa di emettere, ovvero stampare in output, gli statement llvm ir
 * accumulati nel modulo, ovvero il programma convertito in llvm ir code.
 */

void CodeGenerator::emitIR()
{
    std::cout << "\nLLVM IR ";
    std::string status = llvm::verifyModule(*Module, &llvm::errs()) ? "ERROR" : "good";

    std::cout << "(module status: " << status << ")" << std::endl;;
    
    std::cout << ansi::color::bright_black;
    Module->print(llvm::outs(), nullptr);
    std::cout << ansi::color::reset;
}

/*
 * Questa funzione si occupa di costruire un target e compilare il vero codice obj,
 * partendo dal codice IR di llvm.
 * Le funzioni utilizzate sono chiamatedi basso livello llvm che si occupano di inizializzare e
 * richiamare correttamente il sistea operativo per cui si genera il codice.
 * Questo codice llvm verrà compilato per un'architettura Windows.
 */

void CodeGenerator::buildTargetObj(const std::string& target_path, bool debug)
{
    //INIT TARGET
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();

    //CREA TARGETMACHINE
    auto TargetTriple = llvm::sys::getDefaultTargetTriple();

    if (llvm::verifyModule(*Module, &llvm::errs())) {
        llvm::errs() << (clr::red + "\nLLVM Module is invalid\n" + clr::reset);
        return;
    }
    Module->setTargetTriple(TargetTriple);

    std::string Error;

    auto Target = llvm::TargetRegistry::lookupTarget(TargetTriple, Error);

    if (!Target) {
        llvm::errs() << (clr::red + Error + clr::reset);
        return;
    }

    llvm::TargetOptions opt;
    auto RM = std::optional<llvm::Reloc::Model>();

    auto TargetMachine = Target->createTargetMachine(TargetTriple, "x86-64", "", opt, RM);
    if (!TargetMachine) {
        llvm::errs() << (clr::red + "Error creating TargetMachine\n" + clr::reset);
        return;
    }

    Module->setDataLayout(TargetMachine->createDataLayout());

    //CREAZIONE FILE OBJ
    std::error_code EC;

    llvm::raw_fd_ostream dest(target_path, EC, llvm::sys::fs::OF_None);
    if (EC) {
        std::cout << clr::red;
        std::cout << "Error opening file: " << EC.message() << std::endl;
        std::cout << clr::reset;
        return;
    }
    llvm::legacy::PassManager pass;

    if (TargetMachine->addPassesToEmitFile(pass, dest, nullptr, llvm::CodeGenFileType::ObjectFile))
    {
        llvm::errs() << (clr::red + "Cannot emit object file\n" + clr::reset);
        return;
    }

    pass.run(*Module.get());
    dest.flush();

    if(!debug) return;

    std::cout << "\nDebug info:";

    std::cout << clr::bright_black << std::endl;
    std::cout << "Target triple:" << TargetTriple << std::endl;
    std::cout << "Functions in module:" << Module->size() << std::endl;
    std::cout << "dest.has_error():" << dest.has_error() << std::endl;

    std::cout << clr::reset << std::endl;

    return;
}

/*
 * Questa funzione si interfaccia con il vero codice di linking, in modo da isolare la
 * logica del linker e le inclusioni di windows.
 */

bool CodeGenerator::link(const std::string &objFile, const std::string &outputExe, bool debug)
{
    return linker::lld_link(objFile, outputExe, debug);
}