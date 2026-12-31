import time
import argparse
import os
from sys import stdin, stdout
from typing import TextIO, Tuple, List


parser = argparse.ArgumentParser(prog="tap.py", description="", epilog="")
parser.add_argument("-v", "--verbose", action="store_true")
args = parser.parse_args()


def format_time(time: float) -> str:
    hours = int(time // 3600)
    minutes = int((time % 3600) // 60)
    seconds = int(time % 60)
    miliseconds = int((time % 1) * 1000)

    output = ""

    if hours > 0:
        output += str(hours) + " h "

    if minutes > 0:
        output += str(minutes) + " m "

    if seconds > 0:
        output += str(seconds) + " s "

    if miliseconds > 0:
        output += str(miliseconds) + " ms"
    elif output == "":
        return "0 ms"

    return output

FAIL = "not ok"
NOT_FAIL = "ok"


class TestResult:

    def __init__(self, failed: bool, message: str, time: float) -> None:
        self.failed = failed
        self.message = message
        self.time = time

    def display(self) -> None:
        if args.verbose:
            print(f"test {self.message} ran in {format_time(self.time)} and {"failed" if self.failed else "passed"}")
        elif self.failed:
            print(f"test {self.message} failed")

def parse_plan(line: str) -> Tuple[int, int]:
    dot_start = line.find(".")
    num1 = int(line[:dot_start])
    num2 = int(line[dot_start + 2:])
    return (min(num1, num2), max(num1, num2))

class TestGroupResult:
     

    def __init__(self, input : TextIO):
        self.results : List[TestResult] = []


        plan_line = input.readline()
        min, max = parse_plan(plan_line)        
        assert min <= 1 and min >= 0
        i = min
        while i <= max:
            time_start = time.time()
            line = input.readline()
            time_end = time.time()

            failed = None
            if line[:len(NOT_FAIL)] == NOT_FAIL: 
                failed = False
            elif line[:len(FAIL)] == FAIL: 
                failed = True
            else:
                print(f"unknown start of test status for line {line}")
                exit(1)

            message = line[line.find("-") + 2:-1]
            
            result = TestResult(failed, message, time_end - time_start)
            self.results.append(result)
            result.display()

            i += 1

    def get_num_failed(self) -> int:
        num_failed = 0
        for result in self.results:
            
            if result.failed:
                num_failed += 1

        return num_failed



def main():


    os.set_blocking(stdout.fileno(), True)
    total_failed = 0
    while True:
        line = stdin.readline() 
        if line == "tests done\n":
            break
        assert line.startswith("group:"), "expected \"group: name\" at the start of a group"
        name = line[len("group:"):-1]
        result = TestGroupResult(stdin)
        num_failed = result.get_num_failed()
        if num_failed != 0:
            print(f"{num_failed} tests from group {name} failed")
        else:
            print(f"all tests from group {name} passed")
        total_failed += num_failed
         
        line = stdin.readline() 
        assert line.strip() == ("group end"), f"expected \"group end\" at the end of a group, not {line}"
    
    if total_failed != 0:
        print(f"{total_failed} tests failed")
    else:
        print("all tests passed")
        exit(0)

if __name__ == "__main__":
    main()
