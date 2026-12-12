from parser import Parser, ParserError
from lexer import Lexer, LexerError
from interpreter import Interpreter
import sys, json
from console import modo_calculadora_de_expresiones
from version import __version__
from time import perf_counter_ns
from sysargs import *
from colorama import Fore, Style, init

init(autoreset=True)

def main() -> None:

    process_params(sys.argv)

    if ACTIVE_PARAMS['--version']:
        print(f"HEZA LANG v{__version__}", flush=True)
        return

    if ACTIVE_PARAMS['--help']:
        print(HELP_MESSAGE)
        return

    if ACTIVE_PARAMS['--builtins']:
        from utils.funs import BUILTINT_DEFINITION, SUPERINDEX_DEFINITIONS
        BI = {
            "builtins-functions": [
                {
                    "name": bif.name,
                    "args": bif.args,
                    "doc": bif.docstring,
                    "type": bif.return_type
                } for bif in BUILTINT_DEFINITION.values()
            ],
            "builtins-superfunctions": [
                {
                    "super-index": sif.sup_index,
                    "doc": sif.docstring,
                    "type": sif.return_type
                } for sif in SUPERINDEX_DEFINITIONS.values()
            ]
        }
        print(json.dumps(BI))
        return

    if ACTIVE_PARAMS['--console']:
        modo_calculadora_de_expresiones()
        return

    try:

        code = open(ACTIVE_PARAMS['filePath'], encoding="UTF-8").read()

        lexer = Lexer(code)
        tokens = lexer.tokenize()

        if ACTIVE_PARAMS['--tokens']:
            print(f'TOKENS: \n\n{"\n".join([str(t) for t in tokens])}\n\n')

        parser = Parser(tokens)
        ast = parser.parse_program()

        if ACTIVE_PARAMS['--ast']:
            print("AST: \n\n" + json.dumps(ast,indent=2) + "\n\n")

        heza = Interpreter(ast)

        t0 = perf_counter_ns()
        heza.run()
        t1 = perf_counter_ns()

        if ACTIVE_PARAMS['--debug']:
            heza.debug()

        if not ACTIVE_PARAMS['--notimer']:
            print(Fore.GREEN + f"\n\nExecution Time: {((t1 - t0) / 1_000_000):.4f} ms.")

    except FileNotFoundError:
        print(Fore.LIGHTRED_EX + Style.BRIGHT + f"Archivo '{ACTIVE_PARAMS['filePath']}' no encontrado")
        sys.exit()
    except (LexerError, ParserError) as e:
        print(e)
        sys.exit()

if __name__ == "__main__":
    main()