# Heza Lang

Heza es un lenguaje interpretado para escribir programas con una sintaxis inspirada en las matemáticas. El intérprete analiza los archivos `.hz` en Python y delega las operaciones sobre valores a HSCE, su motor de cálculo en C++ enlazado mediante pybind11.

## Capacidades actuales

El runtime está enfocado en cálculos con valores finitos:

- Números, textos, booleanos, tuplas, listas mutables y conjuntos finitos.
- Valores especiales: `null`, infinito (`∞`) e indeterminado (`∄`). La división por cero produce indeterminado.
- `∅` representa el conjunto vacío.
- Objetos, referencias y funciones pueden almacenarse y usarse como valores. Los bloques de código se invocan, pero no son valores.
- Operaciones aritméticas y lógicas, comparaciones, operadores de conjuntos, producto punto, rangos inclusivos (`inicio..fin:paso`), filtros, mapeos y cuantificadores sobre colecciones finitas.
- Funciones de usuario, condicionales, bucles, entrada/salida, importación de módulos y funciones integradas.
- Funciones integradas `max`, `min`, `rand`, las funciones trigonométricas circulares e hiperbólicas y sus inversas, `ln`, `exp`, `sqrt`, `floor` y `ceil`.

El runtime también admite cálculo simbólico algebraico básico con `@Scalar`, derivadas, sustitución y `simplify`; lógica abstracta con `@Bool`; y operaciones formales con conjuntos abstractos `@Set`. Las funciones trigonométricas simbólicas, integrales y límites todavía no están implementados.

## Ejemplo

```heza
values = 1..5
squares = {x ^ 2 | x ∈ values}
total = ∑(x ∈ squares, x)

Sys.out << "Suma de cuadrados:" , total
```

## Instalación y uso

En Windows x64, descarga el instalador más reciente:

[Descargar Heza para Windows](https://github.com/bellosprojects/Heza-Lang/releases/latest/download/HezaSetup-Windows.exe)

También puedes clonar el repositorio y seguir el flujo de compilación y pruebas de [GitHub Actions](.github/workflows/main.yml). El CI compila HSCE, ejecuta la suite de pruebas y prueba el programa de ejemplo.

## Documentación

- [Documentación web](https://bellosprojects.github.io/Heza-Lang/)
- [Referencia de sintaxis](docs/views/sintax_reference.html)
- [Ejemplos de documentación](docs/documentation/)

## Extensión de VS Code

La extensión [Heza Support](https://marketplace.visualstudio.com/items?itemName=BellosProjects.heza-support) ofrece resaltado, snippets y herramientas de lenguaje para archivos `.hz`.

## Licencia

Heza Lang se distribuye bajo la licencia [MIT](LICENSE).
