class TypeError(Exception):
    
    def __init__(self, msg: str) -> None:
        self.msg = msg

    def __str__(self) -> str:
        return f"[Error de Tipo]: {self.msg}"