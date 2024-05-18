# 2024-group-05

[![pipeline status](https://git.chalmers.se/courses/dit638/students/2024-group-05/badges/main/pipeline.svg)](https://git.chalmers.se/courses/dit638/students/2024-group-05/badges/main/pipeline.svg)
[![coverage status](https://git.chalmers.se/courses/dit638/students/2024-group-05/badges/main/coverage.svg)](https://git.chalmers.se/courses/dit638/students/2024-group-05/badges/main/coverage.svg)
[![release status](https://git.chalmers.se/courses/dit638/students/2024-group-05/-/badges/release.svg)](https://git.chalmers.se/courses/dit638/students/2024-group-05/-/badges/release.svg)

## 🚘 IntelliDrive

**IntelliDrive** is a student developed project that aims to provide **software solution for self-driving cars**. At the helicopter perspective, the algorithm calculates ground steering wheel angle based on the recording data by processing image frame by frame.
The software is shipped as a C++ microservice integrated with [opendlv-vehicle-view](https://github.com/chalmers-revere/opendlv-vehicle-view) and [h264-decoder](https://github.com/chalmers-revere/opendlv-video-h264-decoder) microservices, algorithm was developed in a data-driven way.

<div style="display: flex; flex-direction: row; justify-content: center;">

<div>
For detecting the cones our algorithm is using HSV filtering followed by noise reduction and multiple morphological operations. Afterwards we applied object detection technologies presented by OpenCV library and separated yellow and blue cones into two distinct arrays ready to be processed by the angle calculation algorithm.

<div style="margin-top: 20px;"></div>
Steering wheel angle algorithm is composed of multiple steps contributing to the final result. Firstly, the desired angle is derived using trigonometry and cone coordinates from the previous step. Moreover, we are using Angular Velocity calculations to eliminate sharp turns in case the direction is not changing drastically. With the help of Linear Regression we could calculate the coefficients and later fine-tune them manually to achieve the best results.

</div>

<img src="assets/toy-story.gif" alt="Demo" width="250"/>

</div>

<img src="assets/demo.webp" alt="Demo" width="500" style="margin-top: 20px"/>

## 🛠️ Installation

The project is designed to be executed on a Linux machine. Please make sure to install and familiarise with the following dependencies before running the project:

- [Linux Ubuntu](https://ubuntu.com/)
- [Docker](https://www.docker.com/)
- [Docker Compose](https://docs.docker.com/compose/)
- [CMake](https://cmake.org/)
- [opendlv-vehicle-view](https://github.com/chalmers-revere/opendlv-vehicle-view)
- [h264-decoder](https://github.com/chalmers-revere/opendlv-video-h264-decoder)


In order to install the project environment, please execute the following steps:

1. Navigate to the directory where you want to clone your project

```
cd intelliDrive
```

2. Clone the repository utilizing SSH key


```
git clone git@git.chalmers.se:courses/dit638/students/2024-group-05.git
```


3. Start opendlv-vehicle view in the folder with .rec files

```
docker run --rm --init --net=host --name=opendlv-vehicle-view -v $PWD:/opt/vehicle-view/recordings -v /var/run/docker.sock:/var/run/docker.sock -p 8081:8081 chrberger/opendlv-vehicle-view:v0.0.64
```

4. Start h264-decoder

```
docker run --rm -ti --net=host --ipc=host -e DISPLAY=$DISPLAY -v /tmp:/tmp h264decoder:v0.0.5 --cid=253 --name=img
```

5. Start IntelliDrive Project

```
navigate to the folder where the Dockerfile is present
docker buildx build -t group5:latest -f Dockerfile.amd64 --load .  // build the project
docker run --rm -ti --init --net=host --ipc=host -v /tmp:/tmp -e DISPLAY=$DISPLAY group5:latest --name=img --width=640 --height=480 // run the project
```

## 📐 System Architecture

The System is designed as a C++ microservice that is retrieving data via Shared Memory. Application is shipped in a docker container ensuring portability and ease of deployment in various environments.

<div style="display: flex; flex-direction: row; justify-content: center;">
    <img src="diagrams/component_diagram.png" alt="Component Diagram" width="500"/>
    <img src="diagrams/deployment_diagram.png" alt="Deployment Diagram" width="500"/>
</div>


## 📝 Team Workflow

 - Adding new features is done using Gitlab issues. Each issue features a short user story/requirement and acceptance criteria.
 - For fixing unexpected behaviour we plan to use Incidents. Each incident includes a section for recreating the issue and another for steps to fix it.
 - Both incidents and issues will be assigned to members during the planning process.
 - For both incidents and issues, templates will be created and used.
 - For both incidents and issues, a new branch has to be created using a dash-case convention starting by the issue number.
 - Each branch merge request has to go through a review process conducted by members who have no contributions to the incoming branch.
 - The Gitlab Kanban board will be used for tracking of issues. (to do, up next, in progress, bug, testing, etc)
 - Labels will be used for connecting issues to assignments.

## 📊 Project Management

The group was adhering to Agile methodology, this included continuous iterative planning of the tasks for every Sprint and delivering a shippable product version at the end of the Sprint. Also, conducting daily meetings and retrospective analysis of our work and continuously improving the group dynamics based on previous sprint results. Every sprint was decided to last for one week. Project planning and monitoring were performed with the help of Gantt and Burndown charts.

<details>
  <summary>1. Gantt Chart</summary>
   <img src="assets/gantt.png" alt="Component Diagram" width="500"/>
</details>

<details>
  <summary>2. Burndown Chart</summary>
    <img src="assets/burndown.png" alt="Deployment Diagram" width="500"/>
</details>

<details>
  <summary>3. Milestones</summary>
    <img src="assets/milestones.png" alt="Deployment Diagram" width="500"/>
</details>


## 📌 Structure of commit messages

Commit messages should be meaningful yet concise. Commit messages should follow the template:

```#[issue number] [Short description in present tense imperative mood]```

## 🫶🏻 Authors and acknowledgment

- Parisa Babaei [@parisab]
- Adam Faundez Laurokari [@faumdez]
- Mariia Zabolotnia [@mariiaz]
- David Schön [@schonda]

## ✨ Project status

Project was developed within DIT639 course that ran from March to May 2024.
