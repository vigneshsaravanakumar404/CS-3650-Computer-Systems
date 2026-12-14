#!/usr/bin/env python3

import unittest

from shell_test_helpers import sh, ShellTestCase, YELLOW, RESET, PrettierTextTestResult

TOKENIZE = "./tokenize"

class ShellTests(ShellTestCase):
    def __init__(self, *args, **kwargs):
        super().__init__(TOKENIZE, *args, **kwargs)

    def test01(self):
        """Recognizes a simple non-special token"""
        self.assertEqual(sh('echo a | ./tokenize'), 'a')

    def test02(self):
        """Recognizes two non-special tokens"""
        self.assertEqual(sh("echo 'a b' | ./tokenize"), "a\nb")
    
    def test03(self):
        """Recognizes three non-special multi-char tokens"""
        self.assertEqual(
                sh("echo 'foo_bar baz      hello' | ./tokenize"), 
                "foo_bar\nbaz\nhello")
  
    def test04(self):
        """Recognizes special characters as tokens"""
        self.assertEqual(sh("echo '(;|)<>' | ./tokenize"), "(\n;\n|\n)\n<\n>")

    def test05(self):
        """Recognizes a string"""
        self.assertEqual(sh("echo '\"hello world\"' | ./tokenize"), "hello world")

    def test06(self):
        """Recognizes strings mixed with other tokens"""
        self.assertEqual(
                sh("echo 'foo \"Lorem ipsum dolor sit amet\" < bar \"consectetur (adipiscing; >elit\"' | ./tokenize"), 
                "foo\nLorem ipsum dolor sit amet\n<\nbar\nconsectetur (adipiscing; >elit")

    def test07(self):
        """Special characters split words without spaces"""
        self.assertEqual(sh("echo 'ls>out.txt|wc' | ./tokenize"), "ls\n>\nout.txt\n|\nwc")

    def test08(self):
        """Tabs separate tokens"""
        self.assertEqual(sh("printf 'a\\tb\\n' | ./tokenize"), "a\nb")

    def test09(self):
        """An unterminated string runs to the end of the line"""
        self.assertEqual(sh("echo 'a \"b c' | ./tokenize"), "a\nb c")



if __name__ == '__main__':
    print(f"-= {YELLOW}Running tests for {TOKENIZE}{RESET} =-")
    unittest.main(testRunner = unittest.TextTestRunner(resultclass = PrettierTextTestResult))


