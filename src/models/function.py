from collections.abc import Callable
from typing import TYPE_CHECKING, Any

import engine.HSCE as cas

if TYPE_CHECKING:
    from .bool import Bool
    from .scope import Scope
    from interpreter import Interpreter

class Function:

    def __init__(self, args: list[str], expresions: list[dict[str, Any]]) -> None:
        self.args = args
        self.expresions = expresions
            
    def __repr__(self) -> str:
        return f"Function({', '.join(self.args)})"

    def __str__(self) -> str:
        return self.__repr__()
class HezaFunction:
    """Objeto invocable para funciones definidas con 'function' (a trozos)."""
    def __init__(self, func_def: Function, closure: "Scope") -> None:
        self.func_def : Function = func_def
        self.closure: "Scope" = closure

    def __eq__(self, other: object) -> bool:
        return (
            isinstance(other, HezaFunction)
            and self.func_def is other.func_def
            and self.closure is other.closure
        )

    def __hash__(self) -> int:
        return hash((id(self.func_def), id(self.closure)))

    def call(self, args: list[object], interpreter: "Interpreter") -> object:

        if len(self.func_def.args) != len(args):
            raise ValueError("Número de parámetros incorrecto")
        
        from .scope import Scope
        from utils.evaluator import _truthy, evaluate_node_from_scope

        new_scope = Scope(self.closure)
        for name, val in zip(self.func_def.args, args):
            new_scope.add_var(name, val, in_this=True)

        for expr in self.func_def.expresions:
            cond = evaluate_node_from_scope(expr['condition'], new_scope, interpreter)
            if _truthy(cond, new_scope, interpreter):
                return evaluate_node_from_scope(expr['expresion'], new_scope, interpreter)
        return cas.NullExpr()

    def to_bool(self) -> "Bool":

        from .bool import Bool
        return Bool(True)

    def print(self) -> str:
        return "Fun(" + ", ".join(self.func_def.args) + ")"

    def __repr__(self) -> str:
        return self.print()

    def __str__(self) -> str:
        return self.print()


class BuiltinFunction:
    def __init__(
        self, name: str, implementation: Callable[..., object]
    ) -> None:
        self.name = name
        self.implementation = implementation

    def call(
        self, args: list[object], interpreter: "Interpreter | None"
    ) -> object:
        return self.implementation(*args)

    def __eq__(self, other: object) -> bool:
        return isinstance(other, BuiltinFunction) and self.name == other.name

    def __hash__(self) -> int:
        return hash((BuiltinFunction, self.name))

    def __str__(self) -> str:
        return f"Fun({self.name})"

    def __repr__(self) -> str:
        return str(self)