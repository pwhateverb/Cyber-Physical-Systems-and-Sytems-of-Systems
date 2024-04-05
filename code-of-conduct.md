# Code of Conduct

## How do we plan to collaborate?

- Clear assignment of roles and responsibilities in a fair and reasonable manner
- Define clear milestones based on the difficulty and predefined deadlines
- Establish a project schedule and timeline

## How do we ensure that everyone in our group stays informed about the individual contributions?

- Use a visual tool to track progress and identify blockers such as Kanban board
- Regularly review progress as a team in dedicated meetings
- Ensure that all team members have access to necessary tools and resources

## How do we ensure knowledge transfer among our team members?

- Create and maintain detailed documentation of the project, including design decisions, code structure, and workflows
- Encourage collaboration and open communication both online and in person
- Good commenting, code reviews, and pair programming
- Organize meetings where we would share and learn new skills and technologies

## What is our usual communication plan?

- Use multiple channels of communication to ensure effective collaboration. This includes weekly meetings, communicating via Discord and also in-person communication on campus.
- Clearly define communication expectations such as response times, preferred methods of communication, etc.

## How will we solve conflicts?

- Establish clear project goals and milestones to avoid misunderstandings
- Encourage open discussions for large design decisions
- In the case of conflict, perform a meeting for discussion and find a middle ground, encourage active listening and empathy
- Identify a mediator or arbitrator in advance to help resolve conflicts

## How do you plan to ensure responsible use of LLMs in your project and how do you transparently and traceability document the use of LLMs?

- Application: Clear comments to indicate when an LLM was used to generate material. This can be done with the use of version control systems, such as Git, to keep track of changes.
- Risk: If asked to produce code, it may produce faulty code that goes undetected because the user doesn’t fully comprehend what the LLM produced
- Application: A reliable way to apply an LLM is to give it completed code and ask it for feedback, like an extra merge request reviewer. This minimizes potential faults because it only provides information.
- Limitation: An LLM is limited by its lack of ability to code with large scopes. It may be able to complete one simple function, but struggles when creating concrete code for multiple classes that interact with each other.
- Limitation: It is limited by its data that it is trained by. If it is asked to create code with matplotlib.py it will likely produce best practice code. However, if asked to produce code with a small library that we made for a project, it will need to be provided with that data.
- Application: Emphasise quality assurance of the LLM answers by cross-checking any obtained information with credible sources(ex. Official documentation, scientific pages) and confirming the validity of the information. 
- Risk: Moreover, any sensitive information can’t be provided to the LLM according to the sensitive content policy. In such cases, our team should rather try to ask LLM general theoretical questions aiming not to disclose any private sensitive data.
- Application: Also, we will use a peer-review validation process, which can also be incorporated into the merge reviews. Meaning, that every information obtained from the LLM should be cross-checked by the other team members promoting higher quality and code standards.
- Application: Maintain detailed records of LLM usage, including input data, output results, etc.


This document is the polished version of our ideas created in collaboration with the ollama LLM.