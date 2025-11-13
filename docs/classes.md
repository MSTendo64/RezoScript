# Classes and Object-Oriented Programming

RezoScript supports object-oriented programming with classes, objects, methods, and constructors.

## Table of Contents

- [Defining Classes](#defining-classes)
- [Creating Objects](#creating-objects)
- [Constructors](#constructors)
- [Methods](#methods)
- [The `this` Keyword](#the-this-keyword)
- [Fields](#fields)
- [Inheritance](#inheritance)

## Defining Classes

Classes are defined using the `class` keyword:

```rzs
class Counter {
    var count = 0;
    
    fnc Counter() {
        this.count = 0;
    }
    
    fnc increment() {
        this.count = this.count + 1;
    }
    
    fnc getCount() {
        return this.count;
    }
}
```

## Creating Objects

Create objects by calling the class name as a function:

```rzs
var counter = Counter();
```

You can pass arguments to the constructor:

```rzs
class Person {
    var name;
    var age;
    
    fnc Person(name, age) {
        this.name = name;
        this.age = age;
    }
}

var person = Person("Alice", 30);
```

## Constructors

Constructors are special methods with the same name as the class. They are called automatically when an object is created:

```rzs
class Point {
    var x;
    var y;
    
    fnc Point(x, y) {
        this.x = x;
        this.y = y;
    }
}

var p = Point(10, 20);
```

If no constructor is defined, an empty one is used:

```rzs
class Empty {
    // No constructor needed
}

var obj = Empty();
```

## Methods

Methods are functions defined inside a class:

```rzs
class Calculator {
    fnc add(a, b) {
        return a + b;
    }
    
    fnc multiply(a, b) {
        return a * b;
    }
}

var calc = Calculator();
var sum = calc.add(5, 3);        // 8
var product = calc.multiply(4, 2); // 8
```

## The `this` Keyword

Use `this` to access the object's own fields and methods:

```rzs
class Counter {
    var count = 0;
    
    fnc increment() {
        this.count = this.count + 1;
    }
    
    fnc reset() {
        this.count = 0;
    }
}
```

## Fields

Fields are variables defined in the class:

```rzs
class Person {
    var name = "Unknown";
    var age = 0;
    
    fnc Person(name, age) {
        this.name = name;
        this.age = age;
    }
}
```

Fields can have default values:

```rzs
class Config {
    var timeout = 30;
    var retries = 3;
}
```

## Inheritance

Classes can inherit from other classes:

```rzs
class Animal {
    var name;
    
    fnc Animal(name) {
        this.name = name;
    }
    
    fnc speak() {
        return "Some sound";
    }
}

class Dog {
    var name;
    
    fnc Dog(name) {
        this.name = name;
    }
    
    fnc speak() {
        return "Woof!";
    }
}
```

## Examples

### Basic Class

```rzs
use std;

class Rectangle {
    var width;
    var height;
    
    fnc Rectangle(width, height) {
        this.width = width;
        this.height = height;
    }
    
    fnc area() {
        return this.width * this.height;
    }
    
    fnc perimeter() {
        return 2 * (this.width + this.height);
    }
}

var rect = Rectangle(10, 5);
std.println("Area:", rect.area());           // 50
std.println("Perimeter:", rect.perimeter()); // 30
```

### Class with Methods

```rzs
use std;

class BankAccount {
    var balance = 0;
    
    fnc BankAccount(initialBalance) {
        this.balance = initialBalance;
    }
    
    fnc deposit(amount) {
        this.balance = this.balance + amount;
    }
    
    fnc withdraw(amount) {
        if (amount <= this.balance) {
            this.balance = this.balance - amount;
            return true;
        }
        return false;
    }
    
    fnc getBalance() {
        return this.balance;
    }
}

var account = BankAccount(100);
account.deposit(50);
std.println("Balance:", account.getBalance()); // 150

var success = account.withdraw(75);
std.println("Withdrawal success:", success);   // true
std.println("Balance:", account.getBalance()); // 75
```

### Class with Private Fields

Fields are accessible from outside, but you can use naming conventions:

```rzs
class Person {
    var _name;  // Convention: underscore prefix for "private"
    var _age;
    
    fnc Person(name, age) {
        this._name = name;
        this._age = age;
    }
    
    fnc getName() {
        return this._name;
    }
    
    fnc getAge() {
        return this._age;
    }
}
```

