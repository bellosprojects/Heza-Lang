import models as models
import engine.HSCE as cas

from utils.evaluator import _truthy, evaluate_node_from_scope

import sys, math
from typing import Any, Iterable

class Interpreter:

    def __init__(self, ast: dict[str, Any]) -> None:
        self.ast: dict[str, Any] = ast
        self.scope : models.Scope = models.Scope(None)
        self.initial_scope : models.Scope = self.scope
        self.sep = ""
        self.extra = 0
        self.sys = models.Sys()
        self.create_init_vars()
        sys.setrecursionlimit(100000)

    def _back_scope(self) -> None:

        if self.scope.parent:
            self.scope = self.scope.parent
        else:
            self.scope = self.initial_scope

    def run(self) -> None:

        for command in self.ast['program']:
            self.process(command)

    def create_object_from_external_module(
        self, external_ast: dict[str, Any], alias: str, name: str
    ) -> None:

        external_scope = models.Scope()
        external_scope.builtins = self.scope.builtins.copy()

        for command in external_ast['program']:
            
            tipo = command['type']

            if tipo == 'function':
                
                self.function(command=command, scope=external_scope)

            elif tipo == 'fun':
                self.fun(command=command, scope=external_scope)

            elif tipo == 'object_declaration':
                self.object_declaration(command=command, scope=external_scope)

            elif tipo == 'asignacion':
                self.asignacion(command=command, scope=external_scope)

        attrs = {}
        symbols = external_scope.get_all_symbols()

        for fun_name, fun in symbols['funs'].items():
            attrs[fun_name] = models.HezaFunction(fun, external_scope)

        for block_name, block in symbols['blocks'].items():
            attrs[block_name] = models.HezaBlock(block, external_scope)

        for obj_name, obj in symbols['objects'].items():
            attrs[obj_name] = obj

        for var_name, var in symbols['vars'].items():
            attrs[var_name] = var

        external_object = models.HezaObject(attributes=attrs, name=name)
        self.scope.add_object(name=name, obj=external_object)

        instance_var_value_node = {
            "type": "id",
            "value": name
        }

        procesed_value = evaluate_node_from_scope(instance_var_value_node, scope=self.scope, interpreter=self)

        self.scope.add_var(name=alias, value=procesed_value)

    def create_init_vars(self) -> None:
        self.scope.add_var("e",cas.Number(math.e))
        self.scope.add_var("pi", cas.Number(math.pi))
        self.scope.add_var("𝜋", cas.Number(math.pi))
        self.scope.add_var("LINE", cas.TextExpr("\n"))
        self.scope.add_var("R", cas.RealsSet())

        from utils import funs
        self.scope.builtins = {
            name: models.BuiltinFunction(name, implementation)
            for name, implementation in funs.BUILTIN_FUNCTIONS.items()
        }

    def process(self, command: dict[str, Any]) -> cas.Expr | None | models.Control:
        type = command['type']

        if type == 'asignacion':
            self.asignacion(command)
        elif type == 'reassignment':
            for name, value in zip(command['vars'], command['values']):
                self.scope.modify_var(
                    name,
                    evaluate_node_from_scope(value, self.scope, self),
                )
        elif type == "sys.out":
            self.print(command)
        elif type == 'sys.in':
            self.input(command)

        elif type == 'sys.set':
            prop = evaluate_node_from_scope(command['property'], self.scope, self)
            value = evaluate_node_from_scope(command['value'], self.scope, self)
            if isinstance(prop, cas.TextExpr):
                self.sys.set(prop.__str__(), value) # ============ CORREGIR ===================================
            else:
                raise ValueError("La propiedad de Sys.set debe ser un texto")

        elif type == 'conditional':
            value = self.conditional(command)
            if value:
                return value
        elif type == 'while':
            value = self.while_(command)
            if value:
                return value
        elif type == 'stop':
            return models.Control("stop")
        elif type == 'for':
            value = self.for_(command)
            if value:
                return value
        elif type == 'copy':
            self.copy(command)
        elif type == 'add':
            self.add(command)
        elif type == 'call':
            evaluate_node_from_scope(command, self.scope, self)
        elif type == 'function':
            self.function(command)
        elif type == 'fun':
            self.fun(command)
        elif type == 'use':
            self.use(command)
        elif type == 'return':
            return self.return_(command)
        elif type == 'sys.clear':
            sys.stdout.write("\033[2J\033[H")
        elif type == 'object_declaration':
            self.object_declaration(command)
        elif type == 'expression_statement':
            # Evaluamos y descartamos el resultado
            evaluate_node_from_scope(command['expression'], self.scope, self)
        elif type == 'selectiveUse':
            self.selectiveUse(command)
        else:
            raise ValueError(f"Tipo de instrucción desconocido: {type}")

    def object_declaration(
        self, command: dict[str, Any], scope: models.Scope | None = None
    ) -> None:

        insert_scope = scope if scope else self.scope

        attrs = {}
        for attr_name, default_ast in command['attributes'].items():
            default_val = evaluate_node_from_scope(default_ast, insert_scope, self)
            attrs[attr_name] = default_val
        obj = models.HezaObject(attrs, command['name'])
        insert_scope.add_object(command['name'], obj)
        
    def return_(self, command: dict[str, Any]) -> models.Control:
        return_value = None
        values = [evaluate_node_from_scope(val, self.scope, self) for val in command['values']]
        if len(values) > 1:
            return_value = cas.TupleExpr(values)
        elif len(values) == 1:
            return_value = values[0]
        else:
            return_value = cas.NullExpr()

        return models.Control("return", return_value)
        
    def insert_selective_symbols_from_external_module(
        self, module_ast: dict[str, Any], symbols: list[str]
    ) -> None:
        external_scope = models.Scope()
        external_scope.builtins = self.scope.builtins.copy()

        for command in module_ast['program']:
            
            tipo = command['type']

            if tipo == 'function':
                
                self.function(command=command, scope=external_scope)

            elif tipo == 'fun':
                self.fun(command=command, scope=external_scope)

            elif tipo == 'object_declaration':
                self.object_declaration(command=command, scope=external_scope)

            elif tipo == 'asignacion':
                self.asignacion(command=command, scope=external_scope)

        all_symbols = external_scope.get_all_symbols()

        for fun_name, fun in all_symbols['funs'].items():
            if fun_name in symbols:
                self.scope.add_var(fun_name, models.HezaFunction(fun, external_scope), in_this=True)

        for block_name, block in all_symbols['blocks'].items():
            if block_name in symbols:
                self.scope.add_var(block_name, models.HezaBlock(block, external_scope), in_this=True)

        for obj_name, obj in all_symbols['objects'].items():
            if obj_name in symbols:
                self.scope.add_object(obj_name, obj)

        for var_name, var in all_symbols['vars'].items():
            if var_name in symbols:
                self.scope.add_var(var_name, var)

    def selectiveUse(self, command: dict[str, Any]) -> None:
        from lexer import Lexer
        from parser import Parser
        import os

        module_name = command['module'] + '.hz'

        if not os.path.exists(module_name):
            raise

        module_code = open(module_name, encoding='UTF-8').read()
        module_tokens = Lexer(module_code).tokenize()
        module_ast = Parser(module_tokens).parse_program()
        self.insert_selective_symbols_from_external_module(module_ast=module_ast, symbols=command.get('symbols', []))

    def use(self, command: dict[str, Any]) -> None:

        from lexer import Lexer
        from parser import Parser
        import os

        module_name = command['module'] + '.hz'

        if not os.path.exists(module_name):
            raise

        module_code = open(module_name, encoding='UTF-8').read()
        module_tokens = Lexer(module_code).tokenize()
        module_ast = Parser(module_tokens).parse_program()
        self.create_object_from_external_module(module_ast, command['alias'], command['module'])

    def print(self, command: dict[str, Any]) -> None:

        values = [evaluate_node_from_scope(value, self.scope, self) for value in command['values']]

        self.sys.print(values, self.scope)

    def fun(self, command: dict[str, Any], scope: models.Scope | None = None) -> None:
        insert_scope = scope if scope  else self.scope
        insert_scope.add_block(command['name'], command['params'], command['body'])

    def function(
        self, command: dict[str, Any], scope: models.Scope | None = None
    ) -> None:
        insert_scope = scope if scope  else self.scope
        insert_scope.add_function(command['name'], command['args'], command['expresions'])

    def add(self, command: dict[str, Any]) -> None:

        set_target = command['set']
        set_ = evaluate_node_from_scope(set_target, self.scope, self)

        new_values = [
            evaluate_node_from_scope(value, self.scope, self)
            for value in command['values']
        ]

        if isinstance(set_, models.HezaList):
            for value in new_values:
                set_.append(value)
            return
        if not isinstance(set_, cas.FiniteSet):
            raise TypeError(
                f"Se esperaba un conjunto finito o una lista antes de ← y se encontró {type(set_)}"
            )

        from utils.evaluator import binary_operation
        self._assign_lvalue(
            set_target,
            binary_operation(set_, cas.FiniteSet(new_values), 'union'),
            self.scope,
        )

    def copy(self, commad: dict[str, Any]) -> None:
        
        vars = commad['vars']

        for var in vars:

            value = self.scope.get_value(var_name=var, interpreter=self)
            if isinstance(value, models.HezaBlock):
                raise TypeError("Los bloques no se pueden copiar como valores")

            self.scope.add_var(var, value, in_this=True)

    def asignacion(
        self, command: dict[str, Any], scope: models.Scope | None = None
    ) -> None:

        insert_scope = scope if scope else self.scope
        lvalues = command['lvalues']

        var_name = None

        if len(lvalues) == 1 :
            if lvalues[0].get('type') == 'id':
                var_name = lvalues[0].get('value')

        value = evaluate_node_from_scope(node=command['value'], scope=insert_scope, interpreter=self, var_name=var_name)
        
        if len(lvalues) == 1:
            self._assign_lvalue(lvalues[0], value, insert_scope)
            return

        if isinstance(value, cas.TupleExpr):
            unpacked = [
                value.extract(index)
                for index in range(int(value.cardinality().to_double()))
            ]
        elif isinstance(value, cas.FiniteSet):
            unpacked = list(value)
        elif isinstance(value, models.HezaList):
            unpacked = value.to_list()
        else:
            raise ValueError(
                f"Se esperaba una tupla o conjunto con {len(lvalues)} elementos, "
                f"pero se obtuvo {type(value).__name__}"
            )

        if len(unpacked) != len(lvalues):
            raise ValueError(
                f"El valor tiene {len(unpacked)} elementos, "
                f"pero se esperaban {len(lvalues)}"
            )
        for lvalue, item in zip(lvalues, unpacked):
            self._assign_lvalue(lvalue, item, insert_scope)

    def _assign_lvalue(
        self,
        lvalue_node: dict[str, Any],
        value: object,
        scope: models.Scope,
    ) -> None:
        """Asigna un valor a un lvalue (id, attribute_access, access)"""

        if lvalue_node['type'] == 'id':
            var_name = lvalue_node['value']
            scope.add_var(var_name, value)

        elif lvalue_node['type'] == 'attribute_access':
            obj = evaluate_node_from_scope(lvalue_node['object'], scope, self)

            if not isinstance(obj, models.HezaObject):
                raise TypeError("El lado izquierdo no es un objeto")
            
            obj.set(lvalue_node['attribute'], value)

        elif lvalue_node['type'] == 'access':
            obj = evaluate_node_from_scope(lvalue_node['set'], scope, self)
            index = evaluate_node_from_scope(lvalue_node['index'], scope, self)
            if not isinstance(index, cas.Arithmetics) or not index.is_numeric():
                raise TypeError("El índice debe ser un número")
            index_value = index.to_double()
            if not index_value.is_integer() or index_value < 0:
                raise IndexError("Índice fuera de rango")
            if isinstance(obj, models.HezaList):
                if index_value >= len(obj):
                    raise IndexError("Índice fuera de rango")
                obj[int(index_value)] = value
                return
            if not isinstance(obj, cas.TupleExpr):
                raise TypeError("Solo se puede asignar a un índice de una tupla o lista")
            values = [
                obj.extract(position)
                for position in range(int(obj.cardinality().to_double()))
            ]
            if index_value >= len(values):
                raise IndexError("Índice fuera de rango")
            values[int(index_value)] = value
            self._assign_lvalue(
                lvalue_node['set'],
                cas.TupleExpr(values),
                scope,
            )
        else:
            raise TypeError(f"Tipo de lvalue no soportado: {lvalue_node['type']}")

    def input(self, command: dict[str, Any]) -> None:
        
        for var in command["vars"]:

            new_value = self.sys.get_from_console()

            try:
                self.scope.get_value(var, self)
            except NameError:
                self.scope.add_var(name=var, value=models.Null())

            self.scope.modify_var(var_name=var, new_value=cas.TextExpr(new_value))

    def conditional(
        self, command: dict[str, Any]
    ) -> cas.Expr | None | models.Control:

        branches = command.get('branches', [])
        else_body = command.get('else_body', None)

        for branch in branches:
            condition = evaluate_node_from_scope(branch['condition'], self.scope, self)
            if _truthy(condition, self.scope, self):
                result = self._run_scoped_body(branch['body'])
                if result is not None:
                    return result
                return  # Salir después de ejecutar el bloque

        # Si ninguna condición se cumple y hay else
        if else_body:
            return self._run_scoped_body(else_body)

    def _run_scoped_body(
        self, body: list[dict[str, Any]]
    ) -> cas.Expr | None | models.Control:
        parent = self.scope
        self.scope = models.Scope(parent)
        try:
            for instruction in body:
                result = self.process(instruction)
                if result is not None:
                    return result
        finally:
            self.scope = parent

    def while_(
        self, command: dict[str, Any]
    ) -> cas.Expr | None | models.Control:

        body = command['body']

        while _truthy(
            evaluate_node_from_scope(command['condition'], self.scope, self),
            self.scope,
            self,
        ):
            result = self._run_scoped_body(body)
            if isinstance(result, models.Control):
                if result.type == 'return':
                    return result
                if result.type == 'stop':
                    return None
            elif result is not None:
                return result

    def for_(self, command: dict[str, Any]) -> cas.Expr | None | models.Control:

        from utils.evaluator import _sequence_values

        pattern_type = command.get('pattern_type', 'simple')
        vars_ = command['vars']
        sets = [evaluate_node_from_scope(set, self.scope, self) for set in command['sets']]
        body = command['body']

        if pattern_type == 'tuple':
            if len(sets) != 1:
                raise ValueError("El patrón de tupla requiere exactamente una colección")
            set_obj = sets[0]
            elements = _sequence_values(set_obj, "El patrón de tupla")

            for element in elements:
                if isinstance(element, cas.TupleExpr):
                    values = [
                        element.extract(index)
                        for index in range(int(element.cardinality().to_double()))
                    ]
                elif isinstance(element, models.HezaList):
                    values = element.to_list()
                else:
                    raise ValueError(
                        f"Cada elemento debe ser una tupla o lista, pero se obtuvo {type(element)}"
                    )
                if len(values) != len(vars_):
                    raise ValueError(
                        f"La colección tiene {len(values)} elementos, "
                        f"pero se esperaban {len(vars_)}"
                    )
                result = self._run_loop_iteration(vars_, values, body)
                if isinstance(result, models.Control) and result.type == 'return':
                    return result
                if isinstance(result, models.Control) and result.type == 'stop':
                    return None
                if result is not None:
                    return result
            return None

        if len(vars_) != len(sets):
            raise ValueError("Cada variable del bucle debe tener un conjunto")
        finite_sets = [
            _sequence_values(value, "El bucle ∀")
            for value in sets
        ]

        from itertools import product
        for values in product(*finite_sets):
            result = self._run_loop_iteration(vars_, values, body)
            if isinstance(result, models.Control) and result.type == 'return':
                return result
            if isinstance(result, models.Control) and result.type == 'stop':
                return None
            if result is not None:
                return result

    def _run_loop_iteration(
        self,
        names: list[str],
        values: Iterable[object],
        body: list[dict[str, Any]],
    ) -> cas.Expr | None | models.Control:
        parent = self.scope
        self.scope = models.Scope(parent)
        try:
            for name, value in zip(names, values):
                self.scope.add_var(name, value, in_this=True)
            for instruction in body:
                result = self.process(instruction)
                if result is not None:
                    return result
        finally:
            self.scope = parent

    def debug(self) -> None:
        print(self.scope)