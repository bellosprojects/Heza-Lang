import engine.HSCE as cas
from .scope import Scope

class Sys:

    """
    Objeto Sys
    ---
    controla los aspectos generales del programa
    """

    def __init__(self) -> None:
        self.print_separator = " "
        self.in_prompt = ""
        self.decimals_presicion = 6
        self.max_set_items = 100
        self.out_new_line = True
        self.sci_threshold = 1e6 

    def set(self, property: str, value: object) -> None:
        if property == "print_separator":
            self.print_separator = str(value)
        elif property == "in_prompt":
            self.in_prompt = str(value)
        elif property == "out_new_line":
            if isinstance(value, cas.BoolExpr):
                self.out_new_line = bool(value)
            elif isinstance(value, cas.Arithmetics):
                self.out_new_line = value.to_double() != 0
            else:
                raise TypeError("Sys.out_new_line debe ser booleano o numérico")
        else:
            raise ValueError(f"Propiedad Sys desconocida: {property}")

    def print(self, values: list[object], scope: Scope) -> None:
        from .function import HezaFunction

        rendered_values = []
        for val in values:
            if isinstance(val, cas.Expr):
                rendered = val.simplify().to_str()
            elif isinstance(val, HezaFunction):
                rendered = val.print()
            else:
                printer = getattr(val, "print", None)
                rendered = printer(scope) if callable(printer) else str(val)
            rendered_values.append(rendered)

        print(self.print_separator.join(rendered_values), end="\n" if self.out_new_line else "")

    def get_from_console(self) -> str:
        return str(input(self.in_prompt))