# Heza Lang

Heza es un lenguaje interpretado para escribir programas con una sintaxis inspirada en las matemáticas. El intérprete analiza los archivos `.hz` en Python y delega las operaciones sobre valores a HSCE, su motor de cálculo en C++ enlazado mediante pybind11.

## Capacidades actuales

El runtime está enfocado en cálculos con valores finitos:

- Números, textos, booleanos, tuplas, listas mutables y conjuntos finitos.
- Valores especiales: `null`, infinito (`∞`) e indeterminado (`∄`). La división por cero produce indeterminado.
- `∅` representa el conjunto vacío.
- Objetos, referencias y funciones pueden almacenarse y usarse como valores. Los bloques de código se invocan, pero no son valores.
- Operaciones aritméticas y lógicas, comparaciones numéricas, operadores de conjuntos, rangos inclusivos (`inicio..fin:paso`), filtros, mapeos y cuantificadores sobre colecciones finitas.
- Las tuplas anidadas representan matrices. Vectores y matrices admiten suma/resta elemento a elemento, producto por escalar, producto punto (`∙`), producto vectorial 3D y productos matriciales (`⨉`) con dimensiones compatibles.
- Las normas euclídeas de vectores se escriben `||v||`; `det(A)` calcula el determinante de matrices cuadradas, incluso con entradas simbólicas.
- Funciones de usuario, condicionales, bucles, entrada/salida, importación de módulos y funciones integradas.
- Funciones integradas numéricas (trigonométricas e hiperbólicas, inversas, redondeo, logaritmos, factoriales, divisores), de texto (búsqueda, extracción, transformación, división y unión) y aleatorias (`rand`, `random`, `choice`). Son funciones globales; no requieren métodos sobre los valores.

El runtime también admite cálculo simbólico algebraico con `@Scalar`, derivadas de funciones elementales, sustitución múltiple (`eval(expr, x = a, y = b)`, también encadenable), gradiente y divergencia con `∇(expr, (x, y))`, además de simplificación algebraica; lógica abstracta con `@Bool`; y operaciones formales con conjuntos abstractos `@Set`. Las integrales y los límites todavía no están implementados.

Algunas operaciones finitas siguen intencionalmente restringidas: `<`, `>`, `<=` y `>=` solo ordenan números e infinitos; texto y tuplas solo admiten igualdad, mientras los conjuntos usan sus operadores específicos (`∈`, `⊂`, `∪`, etc.). Las listas admiten concatenación y repetición, pero no álgebra elemento a elemento. El módulo (`%`) y factorial (`!`) simbólicos no están definidos, y funciones discretas o aleatorias como `max`, `min`, `rand` y `choice` no se pueden derivar.

## Ejemplo

```heza
values = 1..5
squares = {x ^ 2 | x ∈ values}
total = ∑(x ∈ squares, x)

Sys.out << "Suma de cuadrados:" , total
```

```heza
vector = (3, 4)
norma = ||vector||
matrix = ((1, 2), (3, 4))
determinante = det(matrix)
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
