#####################################################################
# CS:APP Malloc Lab
# Handout files for students
#
# Copyright (c) 2002, R. Bryant and D. O'Hallaron, All rights reserved.
# May not be used, modified, or copied without permission.
#
######################################################################

***********
Main Files:
***********

mm.{c,h}	
	Your solution malloc package. mm.c is the file that you
	will be handing in, and is the only file you should modify.

mdriver.c	
	The malloc driver that tests your mm.c file

short{1,2}-bal.rep
	Two tiny tracefiles to help you get started. 

Makefile	
	Builds the driver

**********************************
Other support files for the driver
**********************************

config.h	Configures the malloc lab driver
fsecs.{c,h}	Wrapper function for the different timer packages
clock.{c,h}	Routines for accessing the Pentium and Alpha cycle counters
fcyc.{c,h}	Timer functions based on cycle counters
ftimer.{c,h}	Timer functions based on interval timers and gettimeofday()
memlib.{c,h}	Models the heap and sbrk function

*******************************
Building and running the driver
*******************************
To build the driver, type "make" to the shell.

To run the driver on a tiny test trace:

	unix> mdriver -V -f short1-bal.rep

The -V option prints out helpful tracing and summary information.

To get a list of the driver flags:

	unix> mdriver -h



#####################################################################
# CS:APP Malloc Lab
# 학생용 배포 파일
#
# 저작권 (c) 2002, R. Bryant 및 D. O'Hallaron, 모든 권리 보유.
# 허가 없이 사용, 수정, 복사할 수 없습니다.
#
######################################################################

***********
주요 파일
***********

mm.{c,h}	
    여러분이 직접 구현해야 하는 malloc 패키지입니다.
    mm.c 파일이 실제로 제출해야 할 파일이며,
    수정이 허용되는 유일한 파일입니다.

mdriver.c	
    여러분의 mm.c 파일을 테스트하기 위한 드라이버 프로그램입니다.

short{1,2}-bal.rep
    연습용으로 제공되는 아주 작은 트레이스(trace) 파일 2개입니다.
    초기에 테스트해보기에 좋습니다.

Makefile	
    드라이버를 빌드(컴파일)할 때 사용하는 Makefile입니다.

**********************************
드라이버를 위한 기타 지원 파일
**********************************

config.h        malloc lab 드라이버 설정 파일

fsecs.{c,h}     다양한 타이머(timer) 패키지를 위한 래퍼(wrapper) 함수

clock.{c,h}     Pentium 및 Alpha 프로세서의 사이클 카운터에 접근하기 위한 루틴

fcyc.{c,h}      사이클 카운터를 이용한 타이머 함수

ftimer.{c,h}    interval timer와 gettimeofday() 기반의 타이머 함수

memlib.{c,h}    힙(heap)과 sbrk 함수를 모델링한 라이브러리 (메모리 관리 시뮬레이션)

*******************************
드라이버 빌드 및 실행 방법
*******************************
To build the driver, type "make" to the shell.

To run the driver on a tiny test trace:

	unix> mdriver -V -f short1-bal.rep

The -V option prints out helpful tracing and summary information.

To get a list of the driver flags:

	unix> mdriver -h

1. 드라이버를 빌드하려면 (컴파일):
터미널(shell)에서 make를 입력합니다.

2. 작은 테스트 트레이스(short1-bal.rep)로 실행해보기:

	unix> mdriver -V -f short1-bal.rep

-V 옵션은 테스트 과정의 세부 트레이스 및 요약 정보를 출력합니다.

3. 드라이버 옵션 목록을 확인하려면:

	unix> mdriver -h
	
위 명령을 입력하면 사용 가능한 모든 옵션 설명을 볼 수 있습니다.