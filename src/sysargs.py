from colorama import Fore, Style, init

init(autoreset=True)

AVAILABLE_PARAMS = [
    '--notimer',
    '--console',
    '--tokens',
    '--ast',
    '--debug',
    '--help',
    '--version',
    '--builtins'
]

ACTIVE_PARAMS = {
    '--notimer': False,
    '--console': False,
    '--tokens': False,
    '--ast': False,
    '--debug': False,
    '--help': False,
    '--version': False,
    '--builtins': False,
    'filePath': None
}

HELP_MESSAGE = f"""
Para usar Heza Lang sigue la siguiente sintaxis:
{Fore.GREEN + Style.BRIGHT + "heza"} {Fore.WHITE + Style.NORMAL + "filePath"} {Fore.LIGHTBLACK_EX + "args..."}

{Fore.WHITE + """'filePath' es la ruta absoluta o relativa a su archivo .hz
args es una lista de argumentos opcionales

La siguiente tabla muestra los argumentos reconocidos por Heza Lang"""}

{Fore.GREEN + "[--tokens]"}           {Fore.LIGHTBLACK_EX + "Imprime la lista de tokens generada por el Lexer antes de la ejecucion"}
{Fore.GREEN + "[--ast]"}              {Fore.LIGHTBLACK_EX + "Imprime el AST generado por el Parser antes de la ejecucion"}
{Fore.GREEN + "[--console]   "}       {Fore.LIGHTBLACK_EX + 'Activa el modo "Calculadora de Expresiones"'}
{Fore.GREEN + "[--version] "}         {Fore.LIGHTBLACK_EX + "Muestra el numero de version del interprete"}
{Fore.GREEN + "[--notimer]  "}        {Fore.LIGHTBLACK_EX + "Desactiva el temporizador que se imprime al final de la ejecucion"}
{Fore.GREEN + "[--debug] "}           {Fore.LIGHTBLACK_EX + "Muestra el estado del Scope global al final de la ejecucion"}
{Fore.GREEN + "[--help]    "}         {Fore.LIGHTBLACK_EX + "Muestra la lista de argumentos reconocidos y la sintaxis para usar el interprete"}
{Fore.GREEN + "[--builtins]"}         {Fore.LIGHTBLACK_EX + "Muestra la lista de Builtins (Util para el LSP)"}

{Fore.RED + """Todo argumento invalido lanzara una excepcion.

El argumento filePath es obligatorio a menos que se use uno de los siguientes argumetos:"""}
{Fore.LIGHTBLACK_EX + "--console    --version    --help     --builtins"}

{Fore.WHITE + "Ejemplo de uso:"}

{Fore.GREEN + Style.BRIGHT + "heza"} {Fore.YELLOW + Style.NORMAL + '"ruta\\al\\archivo.hz"'} {Fore.LIGHTBLACK_EX + "--notimer --tokens"}
"""

def process_params(args: list[str]):

    for arg in args[1:]:

        if arg.startswith('-'):

            if arg in AVAILABLE_PARAMS:
                ACTIVE_PARAMS[arg] = True

            else:
                raise AttributeError(f"Argumento desconocido: {arg}")

        else:
            if not ACTIVE_PARAMS['filePath']:
                ACTIVE_PARAMS['filePath'] = arg
            else:
                raise AttributeError(f"El argumento 'filePath' ya fue leido, argumento: {arg} desconocido")

    if not (ACTIVE_PARAMS['--console'] or ACTIVE_PARAMS['--help'] or ACTIVE_PARAMS['--version'] or ACTIVE_PARAMS['--builtins']) and not ACTIVE_PARAMS['filePath']:
        raise AttributeError("No se encontro el argumento 'filePath'")