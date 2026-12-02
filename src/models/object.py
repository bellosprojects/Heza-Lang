from typing import NoReturn

from .bool import Bool
from .number import Number
from .text import Text
from .null import Null
from .infinite import Infinite
from .indeterminate import Indeterminate
import engine.HSCE as cas

class HezaObject:
    def __init__(
        self, attributes: dict[str, object] | None = None, name: str | None = None
    ) -> None:
        # attributes es un diccionario {nombre_atributo: valor}
        self.attributes = attributes if attributes is not None else {}
        self.name = name  # opcional, solo para depuración

    def get(self, attr_name: str) -> object:
        if attr_name in self.attributes:
            return self.attributes[attr_name]
        raise AttributeError(f"El objeto '{self.name or ''}' no tiene el atributo '{attr_name}'")

    def set(self, attr_name: str, value: object) -> None:
        self.attributes[attr_name] = value

    def to_bool(self) -> Bool:
        # Un objeto es verdadero si tiene al menos un atributo (o siempre True?)
        # Decidimos que un objeto siempre es True, incluso vacío (coherente con otros lenguajes)
        return Bool(True)

    def to_number(self) -> NoReturn:
        raise ValueError("No se puede convertir un objeto a Number")

    def to_text(self) -> Text:
        # Representación textual: {atr1: val1, atr2: val2, ...}
        parts = [f"{k}: {v}" for k, v in self.attributes.items()]
        return Text("{" + ", ".join(parts) + "}")

    def to_expresion(self) -> NoReturn:
        raise ValueError("No se puede convertir un objeto a Expresion")

    def to_set(self) -> NoReturn:
        # Podríamos convertir los atributos a un conjunto de tuplas (clave, valor)
        # Pero no es necesario, mejor lanzar error
        raise ValueError("No se puede convertir un objeto a Set")

    def to_infinite(self) -> Infinite:
        return Infinite()

    def to_null(self) -> Null:
        return Null()

    def to_indeterminate(self) -> Indeterminate:
        return Indeterminate()

    def to_abs(self) -> Number:
        return Number(len(self.attributes))

    def __eq__(self, other: object) -> bool:
        return self._equals(other, set())

    def _equals(self, other: object, compared: set[tuple[int, int]]) -> bool:
        if not isinstance(other, HezaObject):
            return False
        pair = (id(self), id(other))
        if pair in compared:
            return True
        compared.add(pair)
        if self.attributes.keys() != other.attributes.keys():
            return False
        for key in self.attributes:
            left = self.attributes[key]
            right = other.attributes[key]
            if isinstance(left, HezaObject):
                equal = left._equals(right, compared)
            elif isinstance(left, cas.Expr):
                equal = isinstance(right, cas.Expr) and left.is_equal(right)
            else:
                equal = left == right
            if not equal:
                return False
        return True

    def __ne__(self, other: object) -> bool:
        return not self.__eq__(other)

    def __str__(self) -> str:
        attributes = ", ".join(
            f"{name} = {value}" for name, value in self.attributes.items()
        )
        return f"{self.name or 'Object'}{{{attributes}}}"

    def __repr__(self) -> str:
        return self.__str__()

    def print(self, _scope: object) -> str:
        # Para el método print en conjuntos, podemos reutilizar to_text
        return self.to_text().value