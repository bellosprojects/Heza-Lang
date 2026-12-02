from typing import TYPE_CHECKING, Any

if TYPE_CHECKING:
    from interpreter import Interpreter
    from .bool import Bool
    from .scope import Scope

class Reference:
    
    def __init__(self, value: dict[str, Any]) -> None:
        self.value = value
        self._evaluating = False

    def evaluate(
        self,
        scope: "Scope",
        interpreter: "Interpreter | None",
        allow_block: bool = False,
    ) -> object:
        if self._evaluating:
            raise ValueError("Referencia cíclica")

        from utils.evaluator import evaluate_node_from_scope

        self._evaluating = True
        try:
            return evaluate_node_from_scope(
                self.value, scope, interpreter, allow_block=allow_block
            )
        finally:
            self._evaluating = False

    def __repr__(self) -> str:
        return f"Reference({self.value['type']})"

    def print(self, scope: "Scope") -> str:
        from .object import HezaObject
        from .function import HezaFunction
        from .block import HezaBlock
        import engine.HSCE as cas

        value = self.evaluate(scope, None)
        if isinstance(value, cas.Expr):
            return value.to_str()
        if isinstance(value, HezaObject):
            return value.to_text().value
        if isinstance(value, (HezaFunction, HezaBlock)):
            return value.print()
        return str(value)

    def to_bool(self) -> "Bool":

        from .bool import Bool
        return Bool(True)

    def __hash__(self) -> int:
        return hash("Ref" + str(self.value))