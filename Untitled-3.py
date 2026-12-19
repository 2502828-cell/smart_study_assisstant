def calculate(a, op, b):
    operations = {
        "+": lambda: a + b,
        "-": lambda: a - b,
        "*": lambda: a * b,
        "/": lambda: a / b,
    }

    if op not in operations:
        raise ValueError("Invalid operator")
    if op == "/" and b == 0:
        raise ZeroDivisionError("Cannot divide by zero")
    return operations[op]()


a = float(input("First number: "))
op = input("Operator (+, -, *, /): ")
b = float(input("Second number: "))

try:
    print(calculate(a, op, b))
except (ValueError, ZeroDivisionError) as error:
    print(error)
