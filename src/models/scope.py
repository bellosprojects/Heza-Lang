from .block import Block
from .function import Function
from .object import HezaObject as _HezaObject
from .set import HezaSet as _HezaSet

import engine.HSCE as cas

class Scope:

    """
    Clase Scope de Heza
    
    Attributes:
        vars (dict): Diccionario de variables
        functions (list): Lista de Funciones
        traces (list): Lista de Traces
        parent (Scope|None): Scope padre
    """

    def __init__(self, parent: "Scope | None" = None) -> None:
        self.vars : dict[str, object] = {}
        self.functions : dict[str, Function] = {}
        self.blocks : dict[str, Block] = {}
        self.traces: dict[str, _HezaSet] = {}
        self.objects: dict[str, _HezaObject] = {}
        self.builtins: dict[str, object] = {}
        self.parent : Scope | None = parent
        self.mode : str | None = None

    def __repr__(self) -> str:
        return str(self.vars)
    
    def add_object(self, name: str, obj: _HezaObject) -> None:
        self.objects[name] = obj

    def get_object(self, name: str) -> _HezaObject:
        if name in self.objects:
            return self.objects[name]
        if self.parent:
            return self.parent.get_object(name)
        raise ValueError(f"Objeto '{name}' no definido")

    def add_block(self, name: str, args, body) -> None:
        from .block import Block
        self.blocks[name] = Block(args, body)

    def get_block(self, name: str) -> Block:

        if name in self.blocks:
            return self.blocks[name]

        if not self.parent:
            raise NameError(f"El bloque {name} no existe")

        return self.parent.get_block(name)

    def is_block_here(self, name: str) -> bool:
        if name in self.blocks:
            return True

        if not self.parent:
            return False

        return self.parent.is_block_here(name)

    def add_function(self, name: str, args, expresion) -> None:
        self.functions[name] = Function(args, expresion)

    def is_function_here(self, name: str) -> bool:

        if name in self.functions:
            return True
        
        if not self.parent:
            return False
        
        return self.parent.is_function_here(name)
    
    def get_function(self, name: str) -> Function:
        if name in self.functions:
            return self.functions[name]
        
        if not self.parent:
            raise NameError(f"La funcion {name} no existe")
        
        return self.parent.get_function(name)

    def add_var(
        self, name: str, value: object, initial: bool = True, in_this: bool = False
    ) -> bool:

        if name in self.vars or in_this:

            self.vars[name] = value
            return True
        
        else:

            exists = False

            if self.parent:
                exists = self.parent.add_var(name, value, False)

            if not initial:
                return exists
            
            elif not exists:
                self.vars[name] = value
                return True

        return False

    def modify_var(self, var_name: str, new_value: object) -> None:

        if var_name in self.traces:
            self.traces[var_name].add(new_value)

        if var_name in self.vars:

            self.vars[var_name] = new_value
            return

        if not self.parent:
            raise NameError(f"La variable '{var_name}' no esta declarada")

        self.parent.modify_var(var_name, new_value)

    def get_trace(self, var_name: str) -> _HezaSet:

        if var_name  in self.traces:

            from models import HezaSet

            return HezaSet(self.traces[var_name].values.copy())

        if not self.parent:
            raise NameError(f"La variable {var_name} no contiene trace")
        
        return self.parent.get_trace(var_name)

    def get_value(
        self,
        var_name: str,
        interpreter,
        son: "Scope | None" = None,
        allow_block: bool = False,
    ) -> object:

        """
        Metodo para obtener el valor de un identificador

        Parameters
        =======
            var_name (str) : Nombre de la variable
            son (Scope|None) : Scope hijo para obtener el valor de forma recuersiva en caso de Reference

        Returns
        =======
            Any : El valor obtenido en el scope actual o en el padre

        Raises
        =======
            NameError : La variable no existe
        """

        from models import Reference

        if var_name in self.vars:
            value = self.vars[var_name]
            if isinstance(value, Reference):
                return value.evaluate(son if son else self, interpreter, allow_block=allow_block)
            return value
        
        try:
            obj_ref = self.get_object(var_name)
            from .object import HezaObject
            return HezaObject(obj_ref.attributes.copy(), obj_ref.name)
        except ValueError:
            pass

        # Luego bloques
        if var_name in self.blocks:
            from .block import HezaBlock
            return HezaBlock(self.blocks[var_name], self)

        # Luego funciones matemáticas
        if var_name in self.functions:
            from .function import HezaFunction
            return HezaFunction(self.functions[var_name], self)

        if var_name in self.builtins:
            return self.builtins[var_name]

        if self.parent:
            return self.parent.get_value(var_name, interpreter, self, allow_block)
        raise NameError(f"Variable {var_name} no declarada")

    def type_from_name(self, var_name: str) -> type[object]:

        if var_name not in self.vars:
            raise ValueError(f"Variable {var_name} no declarada")

        return type(self.vars[var_name])
    
    def get_all_symbols(self) -> dict[str, dict]:

        return {
            "vars": self.vars,
            "funs": self.functions,
            "blocks": self.blocks,
            "objects": self.objects
        }