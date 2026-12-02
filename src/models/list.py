from __future__ import annotations

from collections.abc import Iterable, Iterator

import engine.HSCE as cas


class HezaList:
    def __init__(self, values: Iterable[object] = ()) -> None:
        self.items = list(values)

    def __len__(self) -> int:
        return len(self.items)

    def __iter__(self) -> Iterator[object]:
        return iter(self.items)

    def __getitem__(self, index: int) -> object:
        return self.items[index]

    def __setitem__(self, index: int, value: object) -> None:
        self.items[index] = value

    def __contains__(self, value: object) -> bool:
        return any(self._same(item, value) for item in self.items)

    def __eq__(self, other: object) -> bool:
        if not isinstance(other, HezaList) or len(self) != len(other):
            return False
        return all(self._same(left, right) for left, right in zip(self.items, other.items))

    def append(self, value: object) -> None:
        self.items.append(value)

    def to_list(self) -> list[object]:
        return self.items.copy()

    def __str__(self) -> str:
        return "[" + ", ".join(str(value) for value in self.items) + "]"

    def __repr__(self) -> str:
        return str(self)

    @staticmethod
    def _same(left: object, right: object) -> bool:
        if isinstance(left, cas.Expr) and isinstance(right, cas.Expr):
            return left.is_equal(right)
        return left == right
